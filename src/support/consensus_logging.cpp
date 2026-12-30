// Copyright (c) 2026 The DigiByte-II Core developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.

#include <logging.h>

// The standalone consensus C library has no application logger.
// This file is compiled only into libdigibyteconsensus.
BCLog::Logger& LogInstance()
{
    static BCLog::Logger* logger = new BCLog::Logger();
    return *logger;
}

void BCLog::Logger::LogPrintStr(const std::string& str, const std::string& logging_function, const std::string& source_file, int source_line, BCLog::LogFlags category, BCLog::Level level)
{
}
