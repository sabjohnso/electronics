#include <book/book.hpp>

#include <algorithm>

namespace book {

Book::Book(Config config)
    : config_{config},
      bids_{std::vector<std::uint32_t>(config.ladder, 0), std::nullopt},
      asks_{std::vector<std::uint32_t>(config.ladder, 0), std::nullopt} {}

std::vector<Output> Book::apply(const itch::Message& message) {
  std::vector<Output> outputs;
  if (!concerns(message)) {
    return outputs;
  }
  const TopOfBook before = top();
  std::visit([this, &outputs](const auto& m) { on(m, outputs); }, message);
  const TopOfBook after = top();
  if (!(after == before)) {
    outputs.push_back(after);
  }
  return outputs;
}

TopOfBook Book::top() const {
  TopOfBook result{};
  if (bids_.best) {
    result.bid_price = price_of(*bids_.best);
    result.bid_size = bids_.sizes[*bids_.best];
  }
  if (asks_.best) {
    result.ask_price = price_of(*asks_.best);
    result.ask_size = asks_.sizes[*asks_.best];
  }
  return result;
}

std::uint32_t Book::level(itch::Side side, std::uint32_t price) const {
  if (!base_ticks_ || price % config_.tick != 0) {
    return 0;
  }
  const std::uint64_t ticks = price / config_.tick;
  if (ticks < *base_ticks_ || ticks >= *base_ticks_ + config_.ladder) {
    return 0;
  }
  return ladder(side).sizes[ticks - *base_ticks_];
}

void Book::on(const itch::SystemEvent& event, std::vector<Output>&) {
  if (event.code == 'O') {
    clear();
  }
}

void Book::on(const itch::AddOrder& add, std::vector<Output>& outputs) {
  this->add(add.reference, add.side, add.price, add.shares, outputs);
}

void Book::on(const itch::OrderExecuted& executed,
              std::vector<Output>& outputs) {
  reduce(executed.reference, executed.shares, outputs);
}

void Book::on(const itch::OrderCancel& cancel, std::vector<Output>& outputs) {
  reduce(cancel.reference, cancel.shares, outputs);
}

void Book::on(const itch::OrderDelete& erase, std::vector<Output>& outputs) {
  const auto order = orders_.find(erase.reference);
  if (order == orders_.end()) {
    outputs.push_back(Error{ErrorCode::unknown_order, erase.reference});
    return;
  }
  remove(order);
}

void Book::on(const itch::OrderReplace& replace, std::vector<Output>& outputs) {
  const auto order = orders_.find(replace.original);
  if (order == orders_.end()) {
    outputs.push_back(Error{ErrorCode::unknown_order, replace.original});
    return;
  }
  const itch::Side side = order->second.side;
  remove(order);
  add(replace.reference, side, replace.price, replace.shares, outputs);
}

void Book::add(std::uint64_t reference, itch::Side side, std::uint32_t price,
               std::uint32_t shares, std::vector<Output>& outputs) {
  if (orders_.contains(reference)) {
    outputs.push_back(Error{ErrorCode::duplicate_order, reference});
    return;
  }
  if (orders_.size() >= config_.capacity) {
    outputs.push_back(Error{ErrorCode::book_full, reference});
    return;
  }
  const std::optional<std::size_t> index = index_of(price);
  if (!index) {
    outputs.push_back(Error{ErrorCode::price_out_of_range, reference});
    return;
  }
  if (shares == 0) {
    return;
  }
  orders_[reference] = {side, *index, shares};
  grow(side, *index, shares);
}

void Book::reduce(std::uint64_t reference, std::uint32_t shares,
                  std::vector<Output>& outputs) {
  const auto order = orders_.find(reference);
  if (order == orders_.end()) {
    outputs.push_back(Error{ErrorCode::unknown_order, reference});
    return;
  }
  if (shares >= order->second.shares) {
    remove(order);
    return;
  }
  order->second.shares -= shares;
  shrink(order->second.side, order->second.index, shares);
}

void Book::remove(std::unordered_map<std::uint64_t, Order>::iterator order) {
  shrink(order->second.side, order->second.index, order->second.shares);
  orders_.erase(order);
}

// A System Event is for all the stock locates, another message for the
// stock locate of its header.
bool Book::concerns(const itch::Message& message) const {
  if (std::holds_alternative<itch::SystemEvent>(message)) {
    return true;
  }
  const itch::Header& header = std::visit(
      [](const auto& m) -> const itch::Header& { return m.header; }, message);
  return header.locate == config_.locate;
}

void Book::clear() {
  orders_.clear();
  for (Ladder* prices : {&bids_, &asks_}) {
    std::fill(prices->sizes.begin(), prices->sizes.end(), 0);
    prices->best.reset();
  }
  base_ticks_.reset();
}

std::optional<std::size_t> Book::index_of(std::uint32_t price) {
  if (price % config_.tick != 0) {
    return std::nullopt;
  }
  const std::uint64_t ticks = price / config_.tick;
  if (!base_ticks_) {
    const std::uint64_t half = config_.ladder / 2;
    base_ticks_ = ticks > half ? ticks - half : 0;
  }
  if (ticks < *base_ticks_ || ticks >= *base_ticks_ + config_.ladder) {
    return std::nullopt;
  }
  return static_cast<std::size_t>(ticks - *base_ticks_);
}

std::uint32_t Book::price_of(std::size_t index) const {
  return static_cast<std::uint32_t>((*base_ticks_ + index) * config_.tick);
}

Book::Ladder& Book::ladder(itch::Side side) {
  return side == itch::Side::buy ? bids_ : asks_;
}

const Book::Ladder& Book::ladder(itch::Side side) const {
  return side == itch::Side::buy ? bids_ : asks_;
}

// The best bid is the highest index with shares, the best ask the lowest.
void Book::grow(itch::Side side, std::size_t index, std::uint32_t shares) {
  Ladder& prices = ladder(side);
  prices.sizes[index] += shares;
  if (!prices.best) {
    prices.best = index;
    return;
  }
  const bool better = side == itch::Side::buy ? index > *prices.best
                                              : index < *prices.best;
  if (better) {
    prices.best = index;
  }
}

void Book::shrink(itch::Side side, std::size_t index, std::uint32_t shares) {
  Ladder& prices = ladder(side);
  prices.sizes[index] -= shares;
  if (index != *prices.best || prices.sizes[index] != 0) {
    return;
  }
  // The best level is empty: search the ladder for the next one.
  prices.best.reset();
  if (side == itch::Side::buy) {
    for (std::size_t i = index; i > 0; --i) {
      if (prices.sizes[i - 1] != 0) {
        prices.best = i - 1;
        return;
      }
    }
  } else {
    for (std::size_t i = index + 1; i < prices.sizes.size(); ++i) {
      if (prices.sizes[i] != 0) {
        prices.best = i;
        return;
      }
    }
  }
}

}  // namespace book
