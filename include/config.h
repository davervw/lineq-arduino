// config.h
//
// lineq-arduino
// Copyright (c) 2026 by David R. Van Wagner
// MIT License

#ifdef M5TAB5
#include <M5Unified.h>
#define M5STACK
#define RX2 53
#define SDA 53
#define SCL 54
#define SWI2C
#define SerialDef Serial
#define SD SD_MMC
#endif
