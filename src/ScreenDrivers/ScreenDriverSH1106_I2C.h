#ifndef _SCREEN_DRIVER_SH1106_I2C_h
#define _SCREEN_DRIVER_SH1106_I2C_h

#include "AbstractScreenDriverI2C.h"
#include "SH1106/SH1106.h"

namespace IntegerGlass
{
	template<const uint8_t columnOffset = SH1106::Panel128x64::PageStartOffset>
	class TemplateScreenDriverSH1106_128x64x1_I2C : public AbstractScreenDriverI2C<SH1106::Panel128x64::Width, SH1106::Panel128x64::Height, SH1106::I2CAddress>
	{
		using BaseClass = AbstractScreenDriverI2C<SH1106::Panel128x64::Width, SH1106::Panel128x64::Height, SH1106::I2CAddress>;
		static_assert(columnOffset + SH1106::Panel128x64::Width <= SH1106::Width, "SH1106 column offset exceeds controller RAM.");
		static constexpr uint8_t PageCount = SH1106::Panel128x64::Pages;
		static constexpr uint8_t ChunkSize = 31;
		uint8_t NextPage = 0;
		bool TransferFailed = false;

		bool Send(const uint8_t control, const uint8_t* data, const uint8_t size)
		{
			this->WireInstance.beginTransmission(SH1106::I2CAddress);
			const bool written = this->WireInstance.write(control) == 1 && this->WireInstance.write(data, size) == size;
			const bool sent = this->WireInstance.endTransmission() == 0;
			return written && sent;
		}

		bool PushPage(const uint8_t* frameBuffer, const uint8_t page)
		{
			const uint8_t commands[] = { static_cast<uint8_t>(0xb0 + page),
				static_cast<uint8_t>(0x10 | (columnOffset >> 4)), static_cast<uint8_t>(columnOffset & 0x0f) };
			if (!Send(0x00, commands, sizeof(commands))) return false;

			for (uint16_t x = 0; x < BaseClass::ScreenWidth; x += ChunkSize)
			{
				const uint8_t remaining = static_cast<uint8_t>(BaseClass::ScreenWidth - x);
				const uint8_t count = remaining < ChunkSize ? remaining : ChunkSize;
				if (!Send(0x40, frameBuffer + static_cast<uint16_t>(page) * BaseClass::ScreenWidth + x, count)) return false;
			}
			return true;
		}

		bool PushNextPage(const uint8_t* frameBuffer)
		{
			if (!PushPage(frameBuffer, NextPage++))
			{
#if defined(SERIAL_LOG)
				if (!TransferFailed) Serial.println(F("SH1106 I2C frame transfer failed."));
#endif
				TransferFailed = true;
				return false;
			}
			return true;
		}

	public:
		explicit TemplateScreenDriverSH1106_128x64x1_I2C(TwoWire& wire) : BaseClass(wire) {}

		bool Start() override
		{
			delayMicroseconds(SH1106::RESET_DELAY_MICROS);
			this->WireInstance.beginTransmission(SH1106::I2CAddress);
			const bool written = this->WireInstance.write(SH1106::ConfigBatch, sizeof(SH1106::ConfigBatch)) == sizeof(SH1106::ConfigBatch);
			const bool sent = this->WireInstance.endTransmission() == 0;
			if (!written || !sent) return false;
			delayMicroseconds(SH1106::BOOT_DELAY_MICROS);
			const uint8_t on = static_cast<uint8_t>(SH1106::CommandEnum::DisplayOn);
			return Send(0x00, &on, 1);
		}

		void Stop() override { this->WireInstance.end(); }
		bool CanPushBuffer() override { return true; }
		void StartBuffer() override {}
		uint32_t PushBuffer(const uint8_t* frameBuffer) override
		{
			NextPage = 0;
			if (!PushNextPage(frameBuffer)) NextPage = PageCount;
			return 0;
		}
		bool PushingBuffer(const uint8_t* frameBuffer) override
		{
			if (NextPage >= PageCount) return false;
			if (!PushNextPage(frameBuffer)) return false;
			if (NextPage == PageCount) TransferFailed = false;
			return NextPage < PageCount;
		}
		void EndBuffer() override {}
	};

	using ScreenDriverSH1106_128x64x1_I2C = TemplateScreenDriverSH1106_128x64x1_I2C<>;
}

#endif
