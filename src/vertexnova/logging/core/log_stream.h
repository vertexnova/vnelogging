#pragma once
/* ---------------------------------------------------------------------
 * Copyright (c) 2024 Ajeet Singh Yadav. All rights reserved.
 * Licensed under the Apache License, Version 2.0 (the "License")
 *
 * Author:    Ajeet Singh Yadav
 * Created:   June 2024
 *
 * Autodoc:   yes
 * ----------------------------------------------------------------------
 */

#include "vertexnova/logging/export.h"

#include "log_level.h"
#include "time_stamp.h"
#include "logger.h"

#include <memory>
#include <string>
#include <sstream>

namespace vne::log {

/**
 * @class LogStream
 * @brief Provides a streaming interface for logging messages.
 *
 * The LogStream class allows logging messages to be streamed and formatted
 * before being sent to the logger. It captures log details such as message category,
 * severity level, file name, function name, and line number.
 */
class VNE_LOGGING_API LogStream {
   public:
    /**
     * @brief Constructs a LogStream that looks up the logger by name on destruction.
     *
     * Prefer the shared_ptr overload when the logger is already known (avoids a
     * second registry lookup).
     */
    LogStream(const char* logger_name,
              std::string category,
              LogLevel level,
              TimeStampType time_stamp_type,
              std::string file,
              std::string function,
              uint32_t line);

    /**
     * @brief Constructs a LogStream with a pre-resolved logger.
     *
     * Used by VNE_LOG_* macros after the early-out level check so the destructor
     * does not look the logger up again.
     */
    LogStream(std::shared_ptr<ILogger> logger,
              std::string category,
              LogLevel level,
              TimeStampType time_stamp_type,
              std::string file,
              std::string function,
              uint32_t line);

    /**
     * @brief Destructor for LogStream.
     *
     * The destructor sends the accumulated log message to the logger.
     */
    ~LogStream();

    /**
     * @brief Overloaded stream insertion operator.
     *
     * @tparam T The type of the message to be logged.
     * @param msg The message to be logged.
     * @return Reference to the LogStream object to allow chaining.
     */
    template<typename T>
    LogStream& operator<<(const T& msg) {
        msg_stream_ << msg;
        return *this;
    }

   private:
    std::shared_ptr<ILogger> logger_;  //!< Pre-resolved logger (may be null; looked up by name if so).
    const char* logger_name_;          //!< Logger name used when logger_ is null.
    std::string category_;             //!< Log message category name (metadata for the log message)
    LogLevel log_level_;               //!< The severity level of the log message.
    TimeStampType time_stamp_type_;    //!< The type of timestamp to generate.
    std::string file_;                 //!< The name of file where log is generated
    std::string function_;             //!< The name of the function where the log is generated.
    uint32_t line_;                    //!< The line number in the source code where the log is generated.
    std::stringstream msg_stream_;     //!< Internal stream to accumulate the log message.
};

}  // namespace vne::log
