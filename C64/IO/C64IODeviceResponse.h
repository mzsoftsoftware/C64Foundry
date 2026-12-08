#pragma once

#include <QtGlobal>


class C64IODeviceResponse
{
public:
    using RequestId = quint64;

    enum class Result
    {
        Success,
        Failed,
        InvalidParameter,
        DeviceUnavailable,
        RegistrationFailed,
        Cancelled
    };

    explicit C64IODeviceResponse(RequestId requestId)
        : m_requestId(requestId)
    {
    }

    virtual ~C64IODeviceResponse() = default;

    RequestId requestId() const { return m_requestId; }
    Result result() const { return m_result; }
    bool success() const { return m_result == Result::Success; }

    void setResult(Result result) { m_result = result; }

private:
    RequestId m_requestId = 0;
    Result m_result = Result::Failed;
};
