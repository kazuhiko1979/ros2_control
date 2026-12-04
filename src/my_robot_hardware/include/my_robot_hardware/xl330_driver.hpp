#ifndef XL330_DRIVER_HPP
#define XL330_DRIVER_HPP

#define PROTOCOL_VERSION 2.0
#define BAUDRATE 57600

#define ADDR_OPERATING_MODE 11
#define ADDR_TORQUE_ENABLE 64
#define ADDR_GOAL_VELOCITY 104
#define ADDR_GOAL_POSITION 116
#define ADDR_PRESENT_VELOCITY 128
#define ADDR_PRESENT_POSITION 132

#define RAD_TO_DXL_POSITION 651.088636364 // 1 / 0.0174533 / 0.088
#define RAD_S_TO_RPM 9.549 // 60 / (2*PI)
#define RPM_TO_DXL_VELOCITY 4.366812227 // 1 / 0.229

#define OPERATING_MODE_VELOCITY 1
#define OPERATING_MODE_POSITION 3

#include <dynamixel_sdk/dynamixel_sdk.h>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>

class XL330Driver {
    public:
        XL330Driver(std::string device_name){
            portHandler_.reset(dynamixel::PortHandler::getPortHandler(device_name.c_str()));
            packetHandler_ = dynamixel::PacketHandler::getPacketHandler(PROTOCOL_VERSION);
        }

        int init() {
            std::cout << "Initializing connection with robot." << std::endl;

            // Open port
            if (portHandler_->openPort()) {
                std::cout << "Succeeded to open the port!" << std::endl;
            }
            else {
                std::cout << "Failed to open the port!" << std::endl;
                return -1;
            }

            // Set port baudrate
            if (portHandler_->setBaudRate(BAUDRATE)) {
                std::cout << "Succeeded to change the baudrate!" << std::endl;
            }
            else {
                std::cout << "Failed to change the baudrate!" << std::endl;
                portHandler_->closePort();
                return -1;
            }
            return 0;
        }

        void activateWithPositionMode(int dxl_id)
        {
            deactivate(dxl_id);
            writeByte(dxl_id, ADDR_OPERATING_MODE, OPERATING_MODE_POSITION);
            const auto position = readValue(dxl_id, ADDR_PRESENT_POSITION);
            writeValue(dxl_id, ADDR_GOAL_POSITION, position);
            writeByte(dxl_id, ADDR_TORQUE_ENABLE, 1);
        }

        void activateWithVelocityMode(int dxl_id)
        {
            deactivate(dxl_id);
            writeByte(dxl_id, ADDR_OPERATING_MODE, OPERATING_MODE_VELOCITY);
            setTargetVelocityRadianPerSec(dxl_id, 0.0);
            writeByte(dxl_id, ADDR_TORQUE_ENABLE, 1);
        }

        void deactivate(int dxl_id)
        {
            writeByte(dxl_id, ADDR_TORQUE_ENABLE, 0);
        }

        void setTargetPositionRadian(int dxl_id, double command)
        {
            const auto value = static_cast<int32_t>(command * RAD_TO_DXL_POSITION + 2048);
            writeValue(dxl_id, ADDR_GOAL_POSITION, static_cast<uint32_t>(value));
        }

        void setTargetVelocityRadianPerSec(int dxl_id, double command)
        {
            const auto value = static_cast<int32_t>(command * RAD_S_TO_RPM * RPM_TO_DXL_VELOCITY);
            writeValue(dxl_id, ADDR_GOAL_VELOCITY, static_cast<uint32_t>(value));
        }

        double getPositionRadian(int dxl_id)
        {
            const auto value = static_cast<int32_t>(readValue(dxl_id, ADDR_PRESENT_POSITION));
            return (static_cast<double>(value) - 2048) / RAD_TO_DXL_POSITION;
        }

        double getVelocityRadianPerSec(int dxl_id)
        {
            const auto value = static_cast<int32_t>(readValue(dxl_id, ADDR_PRESENT_VELOCITY));
            return static_cast<double>(value) / RPM_TO_DXL_VELOCITY / RAD_S_TO_RPM;
        }

    private:
        void checkReply(int id, uint16_t address, int result, uint8_t error)
        {
            if (result == COMM_SUCCESS && error == 0) {
                return;
            }
            const char *message = result != COMM_SUCCESS ?
                packetHandler_->getTxRxResult(result) : packetHandler_->getRxPacketError(error);
            throw std::runtime_error(
                "DYNAMIXEL ID " + std::to_string(id) + ", address " +
                std::to_string(address) + ": " + message);
        }

        void writeByte(int id, uint16_t address, uint8_t value)
        {
            uint8_t error = 0;
            const int result = packetHandler_->write1ByteTxRx(
                portHandler_.get(), id, address, value, &error);
            checkReply(id, address, result, error);
        }

        void writeValue(int id, uint16_t address, uint32_t value)
        {
            uint8_t error = 0;
            const int result = packetHandler_->write4ByteTxRx(
                portHandler_.get(), id, address, value, &error);
            checkReply(id, address, result, error);
        }

        uint32_t readValue(int id, uint16_t address)
        {
            uint8_t error = 0;
            uint32_t value = 0;
            const int result = packetHandler_->read4ByteTxRx(
                portHandler_.get(), id, address, &value, &error);
            checkReply(id, address, result, error);
            return value;
        }

        std::unique_ptr<dynamixel::PortHandler> portHandler_;
        dynamixel::PacketHandler *packetHandler_;
};

#endif
