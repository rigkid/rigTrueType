#pragma once
#include "core/U_core.h"
#include "packs/rigTrueType/src/Face.h"

class TrueTypeApp : public rigkit::IApp {
  public:
	void setup() override;
	void update(float dt) override;
	void draw() override {}

	const rigkit::typeface::GlyphCover& cover() const { return m_cover; }
	const std::vector<rigkit::typeface::GlyphVertex>& outline() const { return m_outline; }
	bool loaded() const { return m_loaded; }

  private:
	rigkit::typeface::GlyphCover m_cover;
	std::vector<rigkit::typeface::GlyphVertex> m_outline;
	bool m_loaded = false;
	int m_frames = 0;
	bool m_capture = false;
};
