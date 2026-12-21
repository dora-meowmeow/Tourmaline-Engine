/*
 * SPDX-FileCopyrightText: Dora "cat" <cat@thenight.club>
 * SPDX-License-Identifier: MPL-2.0
 *
 * This Source Code Form is subject to the terms of the Mozilla Public License,
 * v. 2.0. If a copy of the MPL was not distributed with this file, You can
 * obtain one at http://mozilla.org/MPL/2.0/.
 */
#ifndef GUARD_TOURMALINE_LOGGING_H
#define GUARD_TOURMALINE_LOGGING_H

#include "Corrade/Containers/Function.h"
#include "Corrade/Containers/String.h"
#include "Corrade/Containers/StringStl.h"     // IWYU pragma: keep
#include "Corrade/Containers/StringStlView.h" // IWYU pragma: keep
#include "Corrade/Containers/StringView.h"
#include "Corrade/Utility/Format.h"
#include "Corrade/Utility/FormatStl.h"

#include <fstream>

/**
 * @file
 * @brief Built-in logging capacities.
 */

namespace Tourmaline::Systems {
/**
 * @brief Static class used for logging
 */
class Logging {
public:
  /**
   * @brief Log severity
   *
   * @note when LogLevel::Error is given as severity to a logging function. The
   * function will throw an std::runtime_error.
   *
   * @warning when LogLevel::Critical is given as severity to a logging
   * function. The function will trigger std::terminate and shutdown the
   * software.
   */
  enum LogLevel { Critical, Error, Warning, Info, Debug, Trace };

  /**
   * @brief When executed, logged messages will also be written to
   * a file.
   * @param file Optional path for the log file. If not specified, the file name
   * will be `./Tourmaline-yy-mm-dd.txt`
   * @param clearContent When set to true the content inside the file will be
   * wiped before writing. This is set to false by default.
   */
  static void LogToFile(Corrade::Containers::String file = "",
                        bool clearContent = false);

  /**
   * @brief Non-formatting logging function.
   *
   * @param message The body of the message.
   * @param position Where this log originates from. Specifying this, while
   * optional, is highly recommended.
   * @param severity How severe this log message is. See
   * Tourmaline::Systems::Logging::LogLevel.
   */
  static void Log(Corrade::Containers::StringView message,
                  Corrade::Containers::StringView position = "Unknown",
                  LogLevel severity = LogLevel::Info);

  /**
   * @brief Logging with formatted text. Lazy style.
   *
   * @tparam Args Types that are used by each argument.
   *
   * @param format The body of the message, `{}` can be used
   * to substitute for arguments.
   * @param position Where this log originates from.
   * @param severity How severe this log message is. See @ref
   * Tourmaline::Systems::Logging::LogLevel.
   * @param args Arguments to format.
   */
  template <class... Args>
  static void LogFormatted(Corrade::Containers::StringView format,
                           Corrade::Containers::StringView position,
                           LogLevel severity, const Args &...args) {
    static Corrade::Containers::String output{Corrade::ValueInit, 4096};
    std::size_t size =
        Corrade::Utility::formatInto(output, format.data(), args...);
    Log(Corrade::Containers::StringView{output.begin(), size}, position,
        severity);
  }

  /**
   * @brief Logging with formatted text. Lazy style.
   *
   * Allows you to LogFormatted without having to specify position or severity.
   * Position is defaulted to "Unknown". Severity by default is assumed to be
   * Tourmaline::Systems::Logging::LogLevel::Info.
   *
   * @tparam Args Types that are used by each argument.
   *
   * @param format The body of the message, `{}` can be used
   * to substitute for arguments.
   * @param args Arguments to format.
   */
  template <class... Args>
  static void LogFormattedLazy(Corrade::Containers::StringView message,
                               const Args &...args) {
    LogFormatted(message, "Unknown", Logging::Info, args...);
  }

  /**
   * @brief Function to run before termination due to
   * Logging::LogLevel::Critical.
   *
   * The function will be called right before std::terminate is called due to a
   * Logging::LogLevel::Critical level log.
   *
   * @note It is heavily suggested that you set this function as a way to save
   * the program state before a critical error termination.
   *
   * @note This can be useful for, for example, taking a save of the game right
   * before a crash.
   */
  static Corrade::Containers::Function<void()> TerminationFunction;

  /**
   * @brief Should the output contain ANSI escape codes.
   *
   * When set to false no ANSI escape codes will be used, otherwise, they will.
   */
  static bool WithANSIColour;

  /**
   * @brief Specifies the lowest log severity that should be printed.
   *
   * This is set to LogLevel::Trace by default so every Log message of any
   * severity is printed.
   */
  static LogLevel MinimumLogSeverity;

private:
  static std::fstream File;
  static const char *LogLevelToColour[Trace + 1];
  static const char *LogLevelToString[Trace + 1];
};
} // namespace Tourmaline::Systems
#endif
