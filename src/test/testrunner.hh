/*
 * Copyright (c) European XFEL GmbH Schenefeld. All rights reserved.
 */

#ifndef TESTRUNNER_HH
#define TESTRUNNER_HH

#include <gtest/gtest.h>

#include <thread>
#include <utility>

#include "karabo/core/DeviceClient.hh"
#include "karabo/core/DeviceServer.hh"
#include "karabo/net/EventLoop.hh"
#include "karabo/data/types/Hash.hh"
#include "karabo/util/PluginLoader.hh"

#define DEVICE_SERVER_ID "testDeviceSrvCpp"
#define LOG_PRIORITY "ERROR" // Can also be "DEBUG", "INFO" or "ERROR"

#define DEV_CLI_TIMEOUT_SEC 2


/**
 * @brief Test fixture for setup/teardown of karabo event loop,
 *        device server, and device client.
 *
 *        This class is generic and does not need to be modified
 *        to support different device classes.
 */
class KaraboDeviceFixture : public testing::Test {
   protected:
    KaraboDeviceFixture();
    ~KaraboDeviceFixture();

    // instantiate an instance of the classID (with the devCfg configuration hash)
    // and return the Device::Pointer for that instance
    karabo::core::Device::Pointer instantiateAndGetPointer(const std::string& classId,
                                                               const std::string& instanceId,
                                                               const karabo::data::Hash& devCfg);
    // create a device server and ask it to instantiate the classID (with the devCfg
    // configuration hash)
    void instantiateWithDeviceServer(const std::string& classId, const std::string& instanceId,
                                     const karabo::data::Hash& devCfg);

    std::thread m_eventLoopThread;
    karabo::core::DeviceServer::Pointer m_deviceSrv;
    karabo::core::DeviceClient::Pointer m_deviceCli;
};

#endif
