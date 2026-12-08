#pragma once

#include <QSharedPointer>
#include <QtGlobal>

#include "C64IODeviceResponse.h"


class C64IODeviceSystem;


class C64IODeviceRequest
{
public:
    using RequestId = C64IODeviceResponse::RequestId;

    virtual ~C64IODeviceRequest() = default;

    C64IODeviceRequest(const C64IODeviceRequest&) = delete;
    C64IODeviceRequest& operator=(const C64IODeviceRequest&) = delete;

    RequestId id() const { return m_id; }
    void setId(RequestId id) { m_id = id; }

    virtual QSharedPointer<C64IODeviceResponse> createResponse() const = 0;

protected:
    C64IODeviceRequest() = default;

private:
    RequestId m_id = 0;
};
