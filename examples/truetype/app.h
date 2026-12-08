#pragma once
#include "core/U_core.h"
#include "packs/rigTrueType/src/Face.h"

#include <string>
#include <vector>

class TrueTypeApp : public rigkit::IApp {
  public:
	void setup() override;
	void update(float dt) override;
	void draw() override {}
	void exit() override;

	const rigkit::typeface::Face& face() const { return m_face; }
	const rigkit::typeface::GlyphCover& stampCover() const { return m_stampCover; }
	const std::vector<rigkit::typeface::GlyphVertex>& heroOutline() const { return m_heroOutline; }
	const std::vector<rigkit::typeface::GlyphCover>& wordCovers() const { return m_wordCovers; }
	const std::vector<float>& wordAdvances() const { return m_wordAdvances; }
	const std::string& sample() const { return m_sample; }
	unsigned stampTex() const { return m_stampTex; }
	const std::vector<unsigned>& wordTex() const { return m_wordTex; }
	float ascent() const { return m_ascent; }
	float descent() const { return m_descent; }
	float heroPx() const { return m_heroPx; }
	float stampPx() const { return m_stampPx; }
	float wordPx() const { return m_wordPx; }
	bool loaded() const { return m_loaded; }

  private:
	void releaseTextures();
	unsigned uploadCover(const rigkit::typeface::GlyphCover& cover);

	rigkit::typeface::Face m_face;
	rigkit::typeface::GlyphCover m_stampCover;
	std::vector<rigkit::typeface::GlyphVertex> m_heroOutline;
	std::vector<rigkit::typeface::GlyphCover> m_wordCovers;
	std::vector<float> m_wordAdvances;
	std::vector<unsigned> m_wordTex;
	std::string m_sample = "Type";
	unsigned m_stampTex = 0;
	float m_ascent = 0.f;
	float m_descent = 0.f;
	float m_heroPx = 180.f;
	float m_stampPx = 72.f;
	float m_wordPx = 56.f;
	bool m_loaded = false;
	int m_frames = 0;
	bool m_capture = false;
};
