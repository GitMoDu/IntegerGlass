#ifndef _INTEGERGLASS_MODULES_KIT_FONT_BITMASK_SEALANT_FONT_TYPE_h
#define _INTEGERGLASS_MODULES_KIT_FONT_BITMASK_SEALANT_FONT_TYPE_h

#include <IntegerGlassFramework.h>
#include "Source.h"

namespace IntegerGlass
{
	namespace Modules
	{
		namespace Kit
		{
			namespace Font
			{
				namespace Bitmask
				{
					/// <summary>
					/// Compact 3x5 font for FPS counters and temperature labels.
					/// Characters: F, P, S, 0-9, minus, and uppercase M, A, X, I, N.
					/// </summary>
					namespace Sealant
					{

						struct FontType4x5
						{
							using dimension_t = uint8_t;
							using glyph_t = Framework::Text::Bitmask::GlyphBitmask<dimension_t>;

							static constexpr bool IsMonospace = true;
							static constexpr Framework::DataSourceTypeEnum DataSourceType = Framework::DataSourceTypeEnum::Flash;

							static constexpr dimension_t GetFontWidth() { return Source3x5::Width; }
							static constexpr dimension_t GetFontHeight() { return Source3x5::Height; }

							static glyph_t GetGlyph(const uint8_t character)
							{
								switch (static_cast<char>(character))
								{
								case 'F':
									return glyph_t{ Source3x5::Atlas + 0, 3, Source3x5::Height };
								case 'P':
									return glyph_t{ Source3x5::Atlas + 5, 3, Source3x5::Height };
								case 'S':
									return glyph_t{ Source3x5::Atlas + 10, 3, Source3x5::Height };
								case '0':
									return glyph_t{ Source3x5::Atlas + 15, 3, Source3x5::Height };
								case '1':
									return glyph_t{ Source3x5::Atlas + 20, 3, Source3x5::Height };
								case '2':
									return glyph_t{ Source3x5::Atlas + 25, 3, Source3x5::Height };
								case '3':
									return glyph_t{ Source3x5::Atlas + 30, 3, Source3x5::Height };
								case '4':
									return glyph_t{ Source3x5::Atlas + 35, 3, Source3x5::Height };
								case '5':
									return glyph_t{ Source3x5::Atlas + 40, 3, Source3x5::Height };
								case '6':
									return glyph_t{ Source3x5::Atlas + 45, 3, Source3x5::Height };
								case '7':
									return glyph_t{ Source3x5::Atlas + 50, 3, Source3x5::Height };
								case '8':
									return glyph_t{ Source3x5::Atlas + 55, 3, Source3x5::Height };
								case '9':
									return glyph_t{ Source3x5::Atlas + 60, 3, Source3x5::Height };
								case 'I':
									return glyph_t{ Source3x5::Atlas + 70, 3, Source3x5::Height };
								case 'A':
									return glyph_t{ Source3x5::Atlas + 75, 3, Source3x5::Height };
								case 'M':
									return glyph_t{ Source3x5::Atlas + 80, 3, Source3x5::Height };
								case 'N':
									return glyph_t{ Source3x5::Atlas + 85, 3, Source3x5::Height };
								case 'X':
									return glyph_t{ Source3x5::Atlas + 90, 3, Source3x5::Height };
								case '-':
									return glyph_t{ Source3x5::Atlas + 95, 3, Source3x5::Height };
								default:
									return glyph_t{ nullptr, 0, 0 };
								}
							}

							static constexpr dimension_t GetAdvance(const char /*printableChar*/)
							{
								return Source3x5::Width;
							}
						};
					}
				}
			}
		}
	}
}
#endif