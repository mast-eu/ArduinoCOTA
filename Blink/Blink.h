#pragma once

// HTTP status codes
namespace Http {
  constexpr int OK = 200;
  constexpr int MovedPermanently = 301;
  constexpr int Found = 302;
  constexpr int TemporaryRedirect = 307;
  constexpr int PermanentRedirect = 308;
}

int lastUpdateCheck = 0;
