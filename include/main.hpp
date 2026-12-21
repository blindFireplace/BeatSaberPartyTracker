#pragma once

#define MOD_EXPORT __attribute__((visibility("default")))
#ifdef __cplusplus
#define MOD_EXPORT_FUNC extern "C" MOD_EXPORT
class Logger;
Logger& getLogger();
#else
#define MOD_EXPORT_FUNC MOD_EXPORT
#endif
