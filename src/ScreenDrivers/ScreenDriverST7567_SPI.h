#ifndef _SCREEN_DRIVER_ST7567_SPI_h
#define _SCREEN_DRIVER_ST7567_SPI_h

#include "AbstractScreenDriverSPI.h"
#include "TemplateScreenDriverRtos.h"
#include "TemplateScreenDriverSpiDma.h"

namespace IntegerGlass
{
	enum class ST7567Panel : uint8_t
	{
		Jlx12864,
		EnhDg128064i
	};

	template<const uint8_t pinCS, const uint8_t pinDC, const uint8_t pinRST,
		const uint32_t spiSpeed = 4000000,
		ST7567Panel panel = ST7567Panel::Jlx12864,
		const uint8_t columnOffset = 4>
	class ScreenDriverST7567_128x64x1_SPI : public AbstractScreenDriverSPI<1024, 128, 64, pinCS, pinDC, pinRST>
	{
		using BaseClass = AbstractScreenDriverSPI<1024, 128, 64, pinCS, pinDC, pinRST>;

	protected:
		using BaseClass::SpiInstance;
		using BaseClass::PinReset;

		SPISettings Settings;

	public:
		ScreenDriverST7567_128x64x1_SPI(SpiType& spi)
			: BaseClass(spi)
			, Settings(spiSpeed, MSBFIRST, SPI_MODE0)
		{}

		bool Start() override
		{
			if (!BaseClass::Start())
			{
				return false;
			}

			PinReset(1000);
			delay(1);
			Command(0xe2);
			Command(0xae);
			Command(0x40);
			Command(0xa1);
			Command(0xc0);
			Command(0xa6);
			Command(panel == ST7567Panel::Jlx12864 ? 0xa3 : 0xa2);
			Command(0x2c);
			delay(50);
			Command(0x2e);
			delay(50);
			Command(0x2f);
			delay(50);
			Command(0x23);
			SetContrast(UINT8_MAX/2);
			ClearDisplay();
			Command(0xa4);
			Command(0xaf);
			return true;
		}

		void SetContrast(uint8_t value)
		{
			const uint8_t contrast = value < 252 ? static_cast<uint8_t>(value >> 2) : 63;
			CommandStart(Settings);
			SpiInstance.transfer(static_cast<uint8_t>(0x81));
			SpiInstance.transfer(contrast);
			CommandEnd();
		}

		void StartBuffer() override {}

		uint32_t PushBuffer(const uint8_t* buffer) override
		{
			for (uint8_t page = 0; page < 8; ++page)
			{
				StartPage(page);
				for (uint8_t x = 0; x < 128; ++x)
				{
					SpiInstance.transfer(buffer[static_cast<size_t>(page) * 128 + x]);
				}
				CommandEnd();
			}
			return 0;
		}

		void EndBuffer() override {}

	protected:
		void CommandStart(SPISettings& settings)
		{
			SpiInstance.beginTransaction(settings);
			digitalWrite(pinDC, LOW);
			if (pinCS != UINT8_MAX)
			{
				digitalWrite(pinCS, LOW);
			}
			delayMicroseconds(1);
		}

		void CommandEnd()
		{
			delayMicroseconds(1);
			if (pinCS != UINT8_MAX)
			{
				digitalWrite(pinCS, HIGH);
			}
			SpiInstance.endTransaction();
			digitalWrite(pinDC, LOW);
		}

		void Command(uint8_t value)
		{
			CommandStart(Settings);
			SpiInstance.transfer(value);
			CommandEnd();
		}

		void StartPage(uint8_t page)
		{
			CommandStart(Settings);
			SpiInstance.transfer(static_cast<uint8_t>(0xb0 | page));
			SpiInstance.transfer(static_cast<uint8_t>(0x10 | (columnOffset >> 4)));
			SpiInstance.transfer(static_cast<uint8_t>(columnOffset & 0x0f));
			digitalWrite(pinDC, HIGH);
			delayMicroseconds(1);
		}

	private:
		void ClearDisplay()
		{
			for (uint8_t page = 0; page < 8; ++page)
			{
				StartPage(page);
				for (uint8_t x = 0; x < 128; ++x)
				{
					SpiInstance.transfer(static_cast<uint8_t>(0));
				}
				CommandEnd();
			}
		}
	};

	template<const uint8_t pinCS,
		const uint8_t pinDC,
		const uint8_t pinRST,
		const uint32_t spiSpeed = 4000000,
		ST7567Panel panel = ST7567Panel::Jlx12864,
		const uint8_t columnOffset = 4>
	class ScreenDriverST7567_128x64x1_SPI_Async
		: public ScreenDriverST7567_128x64x1_SPI<pinCS, pinDC, pinRST, spiSpeed, panel, columnOffset>
	{
		using BaseClass = ScreenDriverST7567_128x64x1_SPI<pinCS, pinDC, pinRST, spiSpeed, panel, columnOffset>;

	protected:
		using BaseClass::SpiInstance;
		using BaseClass::StartPage;
		using BaseClass::CommandEnd;

		uint8_t PushIndex = 0;

	public:
		ScreenDriverST7567_128x64x1_SPI_Async(SpiType& spi) : BaseClass(spi) {}

		uint32_t PushBuffer(const uint8_t* frameBuffer) final
		{
			PushIndex = 0;
			PushPage(frameBuffer);
			return 0;
		}

		bool PushingBuffer(const uint8_t* frameBuffer) final
		{
			if (PushIndex >= 8)
			{
				return false;
			}
			PushPage(frameBuffer);
			return PushIndex < 8;
		}

	private:
		void PushPage(const uint8_t* frameBuffer)
		{
			StartPage(PushIndex);
			for (uint8_t x = 0; x < 128; ++x)
			{
				SpiInstance.transfer(frameBuffer[static_cast<size_t>(PushIndex) * 128 + x]);
			}
			CommandEnd();
			++PushIndex;
		}
	};

#if defined(ARDUINO_ARCH_STM32F1)
	template<const uint8_t pinCS,
		const uint8_t pinDC,
		const uint8_t pinRST,
		const uint32_t spiSpeed = 4000000,
		const uint32_t pushSleepDuration = 0,
		ST7567Panel panel = ST7567Panel::Jlx12864,
		const uint8_t columnOffset = 4>
	class ScreenDriverST7567_128x64x1_SPI_Dma
		: public ScreenDriverST7567_128x64x1_SPI<pinCS, pinDC, pinRST, spiSpeed, panel, columnOffset>
	{
		using BaseClass = ScreenDriverST7567_128x64x1_SPI<pinCS, pinDC, pinRST, spiSpeed, panel, columnOffset>;
		using BaseClass::SpiInstance;
		using BaseClass::StartPage;
		using BaseClass::CommandEnd;

		dma_dev* DmaDevice = nullptr;
		dma_tube DmaChannel = DMA_CH3;
		const uint8_t* FrameBuffer = nullptr;
		uint8_t PushIndex = 0;
		bool PushInProgress = false;
		bool DmaError = false;

	public:
		ScreenDriverST7567_128x64x1_SPI_Dma(SpiType& spi) : BaseClass(spi) {}

		~ScreenDriverST7567_128x64x1_SPI_Dma() override
		{
			WaitForTransfer();
		}

		bool Start() override
		{
			if (PushInProgress)
			{
				return false;
			}
			if (SpiInstance.dev() == SPI1)
			{
				DmaDevice = DMA1;
				DmaChannel = DMA_CH3;
			}
#if BOARD_NR_SPI >= 2
			else if (SpiInstance.dev() == SPI2)
			{
				DmaDevice = DMA1;
				DmaChannel = DMA_CH5;
			}
#endif
#if BOARD_NR_SPI >= 3
			else if (SpiInstance.dev() == SPI3)
			{
				DmaDevice = DMA2;
				DmaChannel = DMA_CH2;
			}
#endif
			else
			{
				return false;
			}
			DmaError = false;
			return BaseClass::Start();
		}

		void Stop() override
		{
			WaitForTransfer();
			BaseClass::Stop();
		}

		bool CanPushBuffer() override
		{
			return DmaDevice != nullptr && !PushInProgress && !DmaError && BaseClass::CanPushBuffer();
		}

		bool HasDmaError() const { return DmaError; }

		uint32_t PushBuffer(const uint8_t* frameBuffer) final
		{
			if (!CanPushBuffer() || frameBuffer == nullptr)
			{
				DmaError = true;
				return 0;
			}
			FrameBuffer = frameBuffer;
			PushIndex = 0;
			PushInProgress = true;
			StartPageDma();
			return pushSleepDuration;
		}

		bool PushingBuffer(const uint8_t* /*frameBuffer*/) final
		{
			if (!PushInProgress)
			{
				return false;
			}

			const uint8_t status = dma_get_isr_bits(DmaDevice, DmaChannel);
			if ((status & DMA_ISR_TEIF1) != 0)
			{
				DmaError = true;
				spi_tx_dma_disable(SpiInstance.dev());
				dma_disable(DmaDevice, DmaChannel);
			}
			else if ((status & DMA_ISR_TCIF1) == 0)
			{
				return true;
			}

			if (!spi_is_tx_empty(SpiInstance.dev()) || spi_is_busy(SpiInstance.dev()))
			{
				return true;
			}

			spi_tx_dma_disable(SpiInstance.dev());
			dma_disable(DmaDevice, DmaChannel);
			dma_clear_isr_bits(DmaDevice, DmaChannel);
			CommandEnd();
			if (DmaError || ++PushIndex == 8)
			{
				PushInProgress = false;
				FrameBuffer = nullptr;
				return false;
			}
			StartPageDma();
			return PushInProgress;
		}

	private:
		void StartPageDma()
		{
			StartPage(PushIndex);
			const uint8_t* pageBuffer = &FrameBuffer[static_cast<size_t>(PushIndex) * 128];
			if (SpiInstance.dmaSendAsync(pageBuffer, 128, true) != 0)
			{
				DmaError = true;
				spi_tx_dma_disable(SpiInstance.dev());
				dma_disable(DmaDevice, DmaChannel);
				while (!spi_is_tx_empty(SpiInstance.dev()) || spi_is_busy(SpiInstance.dev())) {}
				dma_clear_isr_bits(DmaDevice, DmaChannel);
				PushInProgress = false;
				FrameBuffer = nullptr;
				CommandEnd();
			}
		}

		void WaitForTransfer()
		{
			while (PushInProgress)
			{
				PushingBuffer(FrameBuffer);
			}
		}
	};
#endif

#if defined(TEMPLATE_SCREEN_DRIVER_RTOS)
	template<const uint8_t pinCS,
		const uint8_t pinDC,
		const uint8_t pinRST,
		const uint32_t spiSpeed = 4000000,
		const uint32_t pushSleepDuration = 0,
		uint32_t stackHeight = 1500,
		portBASE_TYPE priority = 1
#if defined(TEMPLATE_SCREEN_DRIVER_RTOS_MULTI_CORE)
		, const uint32_t coreAffinity = tskNO_AFFINITY
#endif
		, ST7567Panel panel = ST7567Panel::Jlx12864,
		const uint8_t columnOffset = 4
	>
	using ScreenDriverST7567_128x64x1_SPI_Rtos = TemplateScreenDriverRtos<SpiType,
		ScreenDriverST7567_128x64x1_SPI<pinCS, pinDC, pinRST, spiSpeed, panel, columnOffset>,
		pushSleepDuration, stackHeight, priority
#if defined(TEMPLATE_SCREEN_DRIVER_RTOS_MULTI_CORE)
		, coreAffinity
#endif
	>;
#endif
}
#endif
