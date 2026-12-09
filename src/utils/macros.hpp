#pragma once

#define GLOBAL_STRING inline constexpr std::string_view
#define GLOBAL_VAR inline constexpr auto
#define GLOBAL_ARRAY inline constexpr std::array

#define BEGIN_NAMESPACE(name) namespace name {

#define END_NAMESPACE }
