// SPDX-License-Identifier: GPL-3.0-or-later
// Adapted from psprism (Copyright (C) 2026 Anthony Hofmeister), commit 5bee4129098966a44c2122e820d2d7752cb0dcc2.
// Upstream: https://github.com/anthonyhfm/psprism ; interface and implementation changed for this research.
#pragma once
#include <prism_backend/runtime.hpp>
namespace prism_backend::arm11 {
bool prepare_store(State&,std::uint32_t,std::uint32_t,unsigned);
std::uint32_t load_linked(State&,std::uint32_t);
std::uint32_t store_conditional(State&,std::uint32_t,std::uint32_t,std::uint32_t);
}
