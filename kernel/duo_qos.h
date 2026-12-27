// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <string_view>

namespace idroid::duo_qos {
enum class Role { Default, UI, Background, Cloud };

// Classify at exec, before thread creation. Apps retain a responsive main
// thread across foreground transitions. Extensions inside an app are separate
// executables. Keep browser processes and synchronous UI services responsive.
// Match Cloud daemons, extensions, XPC services, and /System/Library/ helpers
// before the generic .app/ rule so PrivateFrameworks *.app/ daemons such as
// identityservicesd, imagent, and IMTransferAgent are never promoted to UI.
constexpr Role classify(std::string_view path) {
  const auto name = path.substr(path.rfind('/') + 1);
  if (name == "launchd" || name == "xpcproxy") return Role::Default;
  if (name == "SpringBoard" || name == "backboardd" || name == "frontboardd" ||
      name == "FrontBoard" || name == "frontboard" || name == "runningboardd" ||
      name == "WindowServer" || name == "hidd" || name == "audiomxd" ||
      name.starts_with("com.apple.WebKit.")) return Role::UI;
  if (name == "identityservicesd" || name == "trustd") return Role::Cloud;
  if (path.find(".appex/") != path.npos || path.find(".xpc/") != path.npos ||
      path.starts_with("/usr/libexec/") || path.starts_with("/usr/sbin/") ||
      path.starts_with("/System/Library/"))
    return Role::Background;
  if (path.find(".app/") != path.npos) return Role::UI;
  return Role::Default;
}

constexpr int nice(Role role, int normal) {
  switch (role) {
    case Role::UI: return normal > 0 ? 0 : normal;
    case Role::Cloud: return 19;
    case Role::Background: return normal < 15 ? 15 : normal;
    default: return normal;
  }
}
}  // namespace idroid::duo_qos
