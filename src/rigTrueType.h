#pragma once

#include "core/pack/IPack.h"

namespace rigkit {

/**
 * @brief CODE trunk - CPU TTF load / stamp / glyph vertices (stb_truetype).
 * @details No ImGui, no GL, no IRenderer. Leaves call `typeface::loadFace`.
 * Not rigFont (UFO) and not rigVarFont (present / FreeType / atlas).
 */
class rigTrueType : public IPack {
  public:
	rigTrueType();
	bool init() override;
	void setup() override;
};

} // namespace rigkit
