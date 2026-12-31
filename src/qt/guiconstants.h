// Copyright (c) 2009-2020 The Bitcoin Core developers
// Copyright (c) 2014-2025 The DigiByte Core developers
// Distributed under the MIT software license, see the accompanying
// file COPYING or http://www.opensource.org/licenses/mit-license.php.
#ifndef DIGIBYTE_QT_GUICONSTANTS_H
#define DIGIBYTE_QT_GUICONSTANTS_H

#include <chrono>
#include <cstdint>

using namespace std::chrono_literals;

/* A delay between model updates */
static constexpr auto MODEL_UPDATE_DELAY{250ms};

/* A delay between shutdown pollings */
static constexpr auto SHUTDOWN_POLLING_DELAY{200ms};

/* AskPassphraseDialog -- Maximum passphrase length */
static const int MAX_PASSPHRASE_SIZE = 1024;

/* DigiByteGUI -- Size of icons in status bar */
static const int STATUSBAR_ICONSIZE = 16;

static const bool DEFAULT_SPLASHSCREEN = true;

/* Invalid field background style */
#define STYLE_INVALID "background:#ff8a80"

/* Transaction list -- unconfirmed transaction */
#define COLOR_UNCONFIRMED QColor(143, 191, 159)
/* Transaction list -- negative amount */
#define COLOR_NEGATIVE QColor(255, 138, 128)
/* Transaction list -- bare address (without label) */
#define COLOR_BAREADDRESS QColor(143, 191, 159)
/* Transaction list -- TX status decoration - danger, tx needs attention */
#define COLOR_TX_STATUS_DANGER QColor(255, 138, 128)
/* Transaction list -- TX status decoration - default color */
#define COLOR_BLACK QColor(230, 255, 233)

/* Tooltips longer than this (in characters) are converted into rich text,
   so that they can be word-wrapped.
 */
static const int TOOLTIP_WRAP_THRESHOLD = 80;

/* Number of frames in spinner animation */
#define SPINNER_FRAMES 36

#define QAPP_ORG_NAME "One of None"
#define QAPP_ORG_DOMAIN "b0rgcoin.com"
#define QAPP_APP_NAME_DEFAULT "1x0-Qt"
#define QAPP_APP_NAME_TESTNET "1x0-Qt-testnet"
#define QAPP_APP_NAME_SIGNET "1x0-Qt-signet"
#define QAPP_APP_NAME_REGTEST "1x0-Qt-regtest"

/* One gigabyte (GB) in bytes */
static constexpr uint64_t GB_BYTES{1000000000};

// Default prune target displayed in GUI.
static constexpr int DEFAULT_PRUNE_TARGET_GB{2};

#endif // DIGIBYTE_QT_GUICONSTANTS_H
