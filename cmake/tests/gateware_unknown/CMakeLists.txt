cmake_minimum_required(VERSION 3.25)
project(gateware_unknown_fixture LANGUAGES NONE)

include(Gateware)

gateware_sources(sources no_such_module)
