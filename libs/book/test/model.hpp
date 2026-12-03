#pragma once

// A simple model of book::Book for the tests: a map of the live orders,
// and a scan over all of them for the top of the book.

#include <book/book.hpp>
#include <itch/message.hpp>

#include <cstdint>
#include <map>
#include <optional>
#include <vector>

namespace book::test {

class Model {
 public:
  explicit Model(Config config) : config_{config} {}

  std::vector<Output> apply(const itch::Message& message) {
    std::vector<Output> outputs;
    const bool for_all = std::holds_alternative<itch::SystemEvent>(message);
    if (!for_all && header_of(message).locate != config_.locate) {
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

  TopOfBook top() const {
    TopOfBook result{};
    for (const auto& [reference, order] : orders_) {
      if (order.side == itch::Side::buy) {
        if (order.price > result.bid_price || result.bid_size == 0) {
          result.bid_price = order.price;
          result.bid_size = 0;
        }
        if (order.price == result.bid_price) {
          result.bid_size += order.shares;
        }
      } else {
        if (order.price < result.ask_price || result.ask_size == 0) {
          result.ask_price = order.price;
          result.ask_size = 0;
        }
        if (order.price == result.ask_price) {
          result.ask_size += order.shares;
        }
      }
    }
    return result;
  }

  // The live orders of <side> at <price>, together.
  std::uint32_t level(itch::Side side, std::uint32_t price) const {
    std::uint32_t size = 0;
    for (const auto& [reference, order] : orders_) {
      if (order.side == side && order.price == price) {
        size += order.shares;
      }
    }
    return size;
  }

  struct Order {
    itch::Side side;
    std::uint32_t price;
    std::uint32_t shares;
  };

  const std::map<std::uint64_t, Order>& orders() const { return orders_; }

 private:
  static const itch::Header& header_of(const itch::Message& message) {
    return std::visit(
        [](const auto& m) -> const itch::Header& { return m.header; }, message);
  }

  bool on_ladder(std::uint32_t price) {
    if (price % config_.tick != 0) {
      return false;
    }
    const std::uint64_t ticks = price / config_.tick;
    if (!base_ticks_) {
      const std::uint64_t half = config_.ladder / 2;
      base_ticks_ = ticks > half ? ticks - half : 0;
    }
    return ticks >= *base_ticks_ && ticks < *base_ticks_ + config_.ladder;
  }

  void add(std::uint64_t reference, itch::Side side, std::uint32_t price,
           std::uint32_t shares, std::vector<Output>& outputs) {
    if (orders_.contains(reference)) {
      outputs.push_back(Error{ErrorCode::duplicate_order, reference});
    } else if (orders_.size() >= config_.capacity) {
      outputs.push_back(Error{ErrorCode::book_full, reference});
    } else if (!on_ladder(price)) {
      outputs.push_back(Error{ErrorCode::price_out_of_range, reference});
    } else if (shares > 0) {
      orders_[reference] = {side, price, shares};
    }
  }

  void reduce(std::uint64_t reference, std::uint32_t shares,
              std::vector<Output>& outputs) {
    const auto found = orders_.find(reference);
    if (found == orders_.end()) {
      outputs.push_back(Error{ErrorCode::unknown_order, reference});
    } else if (shares >= found->second.shares) {
      orders_.erase(found);
    } else {
      found->second.shares -= shares;
    }
  }

  void on(const itch::SystemEvent& event, std::vector<Output>&) {
    if (event.code == 'O') {
      orders_.clear();
      base_ticks_.reset();
    }
  }

  void on(const itch::AddOrder& add, std::vector<Output>& outputs) {
    this->add(add.reference, add.side, add.price, add.shares, outputs);
  }

  void on(const itch::OrderExecuted& executed, std::vector<Output>& outputs) {
    reduce(executed.reference, executed.shares, outputs);
  }

  void on(const itch::OrderCancel& cancel, std::vector<Output>& outputs) {
    reduce(cancel.reference, cancel.shares, outputs);
  }

  void on(const itch::OrderDelete& erase, std::vector<Output>& outputs) {
    const auto found = orders_.find(erase.reference);
    if (found == orders_.end()) {
      outputs.push_back(Error{ErrorCode::unknown_order, erase.reference});
    } else {
      orders_.erase(found);
    }
  }

  void on(const itch::OrderReplace& replace, std::vector<Output>& outputs) {
    const auto found = orders_.find(replace.original);
    if (found == orders_.end()) {
      outputs.push_back(Error{ErrorCode::unknown_order, replace.original});
      return;
    }
    const itch::Side side = found->second.side;
    orders_.erase(found);
    add(replace.reference, side, replace.price, replace.shares, outputs);
  }

  Config config_;
  std::map<std::uint64_t, Order> orders_;
  std::optional<std::uint64_t> base_ticks_;
};

}  // namespace book::test
