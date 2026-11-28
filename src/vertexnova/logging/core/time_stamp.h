#pragma once
/* ---------------------------------------------------------------------
 * Copyright (c) 2024 Ajeet Singh Yadav. All rights reserved.
 * Licensed under the Apache License, Version 2.0 (the "License")
 *
 * Author:    Ajeet Singh Yadav
 * Created:   JULY-2024
 *
 * Autodoc:   yes
 * ----------------------------------------------------------------------
 */

#include "vertexnova/logging/export.h"

#include <chrono>
#include <iomanip>
#include <sstream>
#include <memory>
#include <cstdint>

namespace vne::log {

/**
 * @enum TimeStampType
 * @brief Specifies the type of timestamp to generate.
 */
enum class TimeStampType {
    eLocal = 0,  //!< Local time
    eUtc = 1     //!< Coordinated Universal Time (UTC)
};

/**
 * @class ITimeProvider
 * @brief Interface for providing the current time.
 */
class VNE_LOGGING_API ITimeProvider {
   public:
    virtual ~ITimeProvider() = default;

    /**
     * @brief Get the current time as a time_t object.
     * @return The current time.
     */
    [[nodiscard]] virtual std::time_t now() const = 0;

    /**
     * @brief Get the local time from a time_t object.
     * @param time The time_t object representing the current time.
     * @return A pointer to a tm structure representing the local time.
     */
    virtual std::tm* localTime(const std::time_t* time) const = 0;

    /**
     * @brief Get the UTC time from a time_t object.
     * @param time The time_t object representing the current time.
     * @return A pointer to a tm structure representing the UTC time.
     */
    virtual std::tm* gmTime(const std::time_t* time) const = 0;
};

/**
 * @class TimeProvider
 * @brief Default implementation of ITimeProvider using the system clock.
 */
class VNE_LOGGING_API TimeProvider : public ITimeProvider {
   public:
    [[nodiscard]] std::time_t now() const override {
        return std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
    }

    std::tm* localTime(const std::time_t* time) const override {
        thread_local std::tm s_result;
#ifdef _WIN32
        localtime_s(&s_result, time);
#else
        localtime_r(time, &s_result);
#endif
        return &s_result;
    }

    std::tm* gmTime(const std::time_t* time) const override {
        thread_local std::tm s_result;
#ifdef _WIN32
        gmtime_s(&s_result, time);
#else
        gmtime_r(time, &s_result);
#endif
        return &s_result;
    }
};

/**
 * @class TimeStamp
 * @brief Generates timestamps based on the specified type (local or UTC).
 *
 * Default construction reuses a shared TimeProvider (no per-call allocation).
 * Output format is "YYYY-MM-DD HH:MM:SS.mmm".
 */
class VNE_LOGGING_API TimeStamp {
   public:
    /**
     * @brief Constructor for TimeStamp.
     * @param type The type of timestamp to generate (local or UTC).
     * @param provider Optional time provider. When null, a shared default
     *                 TimeProvider is used (no allocation per call).
     */
    TimeStamp(TimeStampType type = TimeStampType::eLocal, std::shared_ptr<ITimeProvider> provider = nullptr)
        : type_(type)
        , provider_(provider ? std::move(provider) : defaultProvider()) {}

    /**
     * @brief Format a time_point with millisecond precision.
     * @param tp The time point to format.
     * @param type Local or UTC.
     * @return Formatted string "YYYY-MM-DD HH:MM:SS.mmm".
     */
    [[nodiscard]] static std::string formatTimePoint(std::chrono::system_clock::time_point tp,
                                                     TimeStampType type = TimeStampType::eLocal) {
        // Floor to whole seconds so pre-epoch fractional times yield a positive
        // millisecond remainder (e.g. -123ms → .877 on the previous second).
        const auto boundary = std::chrono::floor<std::chrono::seconds>(tp);
        const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(tp - boundary);
        const std::time_t now_c = std::chrono::system_clock::to_time_t(boundary);

        std::tm result{};
#ifdef _WIN32
        if (type == TimeStampType::eLocal) {
            localtime_s(&result, &now_c);
        } else {
            gmtime_s(&result, &now_c);
        }
#else
        if (type == TimeStampType::eLocal) {
            localtime_r(&now_c, &result);
        } else {
            gmtime_r(&now_c, &result);
        }
#endif

        std::ostringstream time_stream;
        time_stream << std::put_time(&result, "%Y-%m-%d %H:%M:%S") << '.' << std::setfill('0') << std::setw(3)
                    << static_cast<int>(ms.count());
        return time_stream.str();
    }

    /**
     * @brief Get the formatted timestamp as a string (with milliseconds).
     *
     * When using a custom ITimeProvider (tests), milliseconds are ".000"
     * because time_t only has second resolution.
     *
     * @return The formatted timestamp string.
     */
    [[nodiscard]] std::string getTimeStamp() const {
        // Prefer system-clock path with real milliseconds when using the default provider.
        if (provider_ == defaultProvider()) {
            return formatTimePoint(std::chrono::system_clock::now(), type_);
        }

        auto now_c = provider_->now();
        std::tm* ptm = (type_ == TimeStampType::eLocal) ? provider_->localTime(&now_c) : provider_->gmTime(&now_c);

        std::ostringstream time_stream;
        time_stream << std::put_time(ptm, "%Y-%m-%d %H:%M:%S") << ".000";
        return time_stream.str();
    }

   private:
    static std::shared_ptr<ITimeProvider> defaultProvider() {
        static auto s_provider = std::make_shared<TimeProvider>();
        return s_provider;
    }

    TimeStampType type_;                       //!< The type of timestamp to generate
    std::shared_ptr<ITimeProvider> provider_;  //!< The time provider instance
};

}  // namespace vne::log
