#include "app.h"

#include "rendering/U_gladGlfw.h"
#include "core/RigKitEngine.h"
#include "core/pack/MPack.h"
#include "packs/rigComponent/src/rigComponent.h"
#include "packs/rigImGui/src/ImGuiPanel.h"
#include "packs/rigImGui/src/MWindow.h"
#include "packs/rigImGui/src/Mui.h"
#include "packs/rigImGui/src/rigImGui.h"
#include "packs/rigTrueType/src/rigTrueType.h"

#include <imgui.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <spdlog/spdlog.h>
#include <vector>

namespace {

ImU32 ink() {
	return IM_COL32(236, 228, 214, 255);
}
ImU32 inkDim() {
	return IM_COL32(236, 228, 214, 140);
}
ImU32 accent() {
	return IM_COL32(110, 190, 188, 255);
}
ImU32 rule() {
	return IM_COL32(236, 228, 214, 48);
}
ImU32 paper() {
	return IM_COL32(22, 20, 18, 255);
}

void appendQuad(std::vector<ImVec2>& pts, ImVec2 p0, ImVec2 c, ImVec2 p1, int steps) {
	for (int i = 1; i <= steps; ++i) {
		const float t = static_cast<float>(i) / static_cast<float>(steps);
		const float u = 1.f - t;
		pts.push_back(ImVec2(u * u * p0.x + 2.f * u * t * c.x + t * t * p1.x,
							 u * u * p0.y + 2.f * u * t * c.y + t * t * p1.y));
	}
}

void appendCubic(std::vector<ImVec2>& pts, ImVec2 p0, ImVec2 c1, ImVec2 c2, ImVec2 p1, int steps) {
	for (int i = 1; i <= steps; ++i) {
		const float t = static_cast<float>(i) / static_cast<float>(steps);
		const float u = 1.f - t;
		const float uu = u * u;
		const float tt = t * t;
		pts.push_back(
			ImVec2(uu * u * p0.x + 3.f * uu * t * c1.x + 3.f * u * tt * c2.x + tt * t * p1.x,
				   uu * u * p0.y + 3.f * uu * t * c1.y + 3.f * u * tt * c2.y + tt * t * p1.y));
	}
}

void drawOutline(ImDrawList* dl, const std::vector<rigkit::typeface::GlyphVertex>& verts,
				 ImVec2 origin, float scale, ImU32 col, float thickness) {
	std::vector<ImVec2> pts;
	ImVec2 cursor{};
	auto flush = [&]() {
		if (pts.size() >= 2) {
			dl->AddPolyline(pts.data(), static_cast<int>(pts.size()), col, ImDrawFlags_None,
							thickness);
		}
		pts.clear();
	};
	auto map = [&](glm::vec2 p) { return ImVec2(origin.x + p.x * scale, origin.y + p.y * scale); };
	for (const auto& v : verts) {
		const ImVec2 p = map(v.p);
		if (v.kind == rigkit::typeface::VertexKind::Move) {
			flush();
			pts.push_back(p);
			cursor = p;
		} else if (v.kind == rigkit::typeface::VertexKind::Line) {
			pts.push_back(p);
			cursor = p;
		} else if (v.kind == rigkit::typeface::VertexKind::Quad) {
			appendQuad(pts, cursor, map(v.c1), p, 10);
			cursor = p;
		} else if (v.kind == rigkit::typeface::VertexKind::Cubic) {
			appendCubic(pts, cursor, map(v.c1), map(v.c2), p, 12);
			cursor = p;
		}
	}
	flush();
}

void drawCoverImage(ImDrawList* dl, unsigned tex, const rigkit::typeface::GlyphCover& cover,
					ImVec2 origin, float px, ImU32 tint) {
	if (tex == 0 || cover.w <= 0 || cover.h <= 0) {
		return;
	}
	const ImVec2 a(origin.x + static_cast<float>(cover.xoff) * px,
				   origin.y + static_cast<float>(cover.yoff) * px);
	const ImVec2 b(a.x + static_cast<float>(cover.w) * px, a.y + static_cast<float>(cover.h) * px);
	dl->AddImage(static_cast<ImTextureID>(static_cast<intptr_t>(tex)), a, b, ImVec2(0, 0),
				 ImVec2(1, 1), tint);
}

class SpecimenWindow : public rigkit::ImGuiPanel {
  public:
	explicit SpecimenWindow(TrueTypeApp* app)
		: ImGuiPanel("Specimen", ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoDocking |
									 ImGuiWindowFlags_NoSavedSettings |
									 ImGuiWindowFlags_NoScrollbar),
		  m_app(app) {}

	void render() override {
		if (!isVisible() || !m_app) {
			return;
		}
		const ImGuiViewport* vp = ImGui::GetMainViewport();
		const ImVec2 pad = ImGui::GetStyle().DisplayWindowPadding;
		ImGui::SetNextWindowPos(ImVec2(vp->WorkPos.x + pad.x, vp->WorkPos.y + pad.y),
								ImGuiCond_Always);
		ImGui::SetNextWindowSize(ImVec2(std::max(520.f, vp->WorkSize.x - pad.x * 2.f),
										std::max(400.f, vp->WorkSize.y - pad.y * 2.f)),
								 ImGuiCond_Always);
		ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 8.f);
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(28.f, 24.f));
		ImGui::PushStyleColor(ImGuiCol_WindowBg,
							  ImVec4(14.f / 255.f, 13.f / 255.f, 12.f / 255.f, 1.f));
		ImGuiPanel::render();
		ImGui::PopStyleColor();
		ImGui::PopStyleVar(2);
	}

  protected:
	void renderContents() override {
		if (!m_app || !m_app->loaded()) {
			ImGui::TextDisabled("no face loaded");
			return;
		}

		ImDrawList* dl = ImGui::GetWindowDrawList();
		const ImVec2 p0 = ImGui::GetCursorScreenPos();
		const ImVec2 avail = ImGui::GetContentRegionAvail();
		const ImVec2 p1(p0.x + avail.x, p0.y + avail.y);
		dl->AddRectFilled(p0, p1, paper(), 10.f);

		const float pad = 28.f;
		const float left = p0.x + pad;
		const float top = p0.y + pad;
		const float right = p1.x - pad;
		const float bottom = p1.y - pad;

		dl->AddText(ImVec2(left, top), ink(), "Roboto Regular");
		dl->AddText(ImVec2(right - ImGui::CalcTextSize("rigTrueType").x, top), inkDim(),
					"rigTrueType");
		dl->AddText(ImVec2(left, top + 22.f), inkDim(),
					"stampCodepoint  /  glyphOutline  /  advance + kern");

		const float heroBandTop = top + 64.f;
		const float heroBandH = std::max(160.f, (bottom - top) * 0.42f);
		const ImVec2 heroOrigin(left + 24.f, heroBandTop + heroBandH * 0.72f);
		const float outlineScale = heroBandH / m_app->heroPx();
		drawOutline(dl, m_app->heroOutline(), heroOrigin, outlineScale, accent(), 2.2f);

		// Baseline + ascent / descent guides under the hero.
		const float baseY = heroOrigin.y;
		const float ascY = baseY - m_app->ascent() * outlineScale;
		const float descY = baseY - m_app->descent() * outlineScale;
		dl->AddLine(ImVec2(left, baseY), ImVec2(right, baseY), rule(), 1.f);
		dl->AddLine(ImVec2(left, ascY), ImVec2(right, ascY), IM_COL32(110, 190, 188, 40), 1.f);
		dl->AddLine(ImVec2(left, descY), ImVec2(right, descY), IM_COL32(110, 190, 188, 40), 1.f);
		dl->AddText(ImVec2(right - 52.f, baseY + 4.f), inkDim(), "baseline");

		const float splitY = heroBandTop + heroBandH + 28.f;
		dl->AddLine(ImVec2(left, splitY), ImVec2(right, splitY), rule(), 1.f);

		const float colW = (right - left - 24.f) * 0.5f;
		const float stampColX = left;
		const float outlineColX = left + colW + 24.f;
		const float sectionTop = splitY + 18.f;

		dl->AddText(ImVec2(stampColX, sectionTop), inkDim(), "STAMP");
		dl->AddText(ImVec2(outlineColX, sectionTop), inkDim(), "OUTLINE");

		const float stampScale = 1.6f;
		const auto& cover = m_app->stampCover();
		const float stampAscent = m_app->ascent() * (m_app->stampPx() / m_app->heroPx());
		const ImVec2 stampPen(stampColX + 8.f, sectionTop + 28.f + stampAscent * stampScale);
		drawCoverImage(dl, m_app->stampTex(), cover, stampPen, stampScale, ink());

		char stampMeta[96];
		std::snprintf(stampMeta, sizeof(stampMeta), "%d x %d coverage  /  %.0f px", cover.w,
					  cover.h, m_app->stampPx());
		dl->AddText(ImVec2(stampColX, stampPen.y + 16.f), inkDim(), stampMeta);

		const ImVec2 smallOutlineOrigin(outlineColX + 12.f, sectionTop + 110.f);
		drawOutline(dl, m_app->heroOutline(), smallOutlineOrigin, 0.5f, accent(), 1.6f);
		char outlineMeta[96];
		std::snprintf(outlineMeta, sizeof(outlineMeta), "%d verts  /  quad/cubic flattened",
					  static_cast<int>(m_app->heroOutline().size()));
		dl->AddText(ImVec2(outlineColX, sectionTop + 140.f), inkDim(), outlineMeta);

		// Word row: stamp "Type" with advance + kern at 1:1 bitmap pixels.
		const float wordTop = bottom - 96.f;
		dl->AddLine(ImVec2(left, wordTop - 18.f), ImVec2(right, wordTop - 18.f), rule(), 1.f);
		dl->AddText(ImVec2(left, wordTop - 14.f), inkDim(),
					"SAMPLE  (advanceCodepoint + kernCodepoints)");

		float penX = left;
		const float penY = wordTop + 36.f;
		const auto& covers = m_app->wordCovers();
		const auto& adv = m_app->wordAdvances();
		const auto& tex = m_app->wordTex();
		for (size_t i = 0; i < covers.size() && i < tex.size() && i < adv.size(); ++i) {
			drawCoverImage(dl, tex[i], covers[i], ImVec2(penX, penY), 1.f, ink());
			penX += adv[i];
		}
		dl->AddLine(ImVec2(left, penY), ImVec2(std::min(right, penX + 12.f), penY), rule(), 1.f);
		dl->AddText(ImVec2(left, penY + 18.f), inkDim(), m_app->sample().c_str());

		ImGui::Dummy(avail);
	}

  private:
	TrueTypeApp* m_app = nullptr;
};

} // namespace

unsigned TrueTypeApp::uploadCover(const rigkit::typeface::GlyphCover& cover) {
	if (cover.w <= 0 || cover.h <= 0 || cover.a.empty()) {
		return 0;
	}
	std::vector<unsigned char> rgba(static_cast<size_t>(cover.w * cover.h * 4));
	for (int i = 0; i < cover.w * cover.h; ++i) {
		const unsigned char a = cover.a[static_cast<size_t>(i)];
		rgba[static_cast<size_t>(i) * 4 + 0] = 255;
		rgba[static_cast<size_t>(i) * 4 + 1] = 255;
		rgba[static_cast<size_t>(i) * 4 + 2] = 255;
		rgba[static_cast<size_t>(i) * 4 + 3] = a;
	}
	GLuint tex = 0;
	glGenTextures(1, &tex);
	glBindTexture(GL_TEXTURE_2D, tex);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, cover.w, cover.h, 0, GL_RGBA, GL_UNSIGNED_BYTE,
				 rgba.data());
	glBindTexture(GL_TEXTURE_2D, 0);
	return tex;
}

void TrueTypeApp::releaseTextures() {
	if (m_stampTex) {
		GLuint t = m_stampTex;
		glDeleteTextures(1, &t);
		m_stampTex = 0;
	}
	for (unsigned& t : m_wordTex) {
		if (t) {
			GLuint id = t;
			glDeleteTextures(1, &id);
			t = 0;
		}
	}
	m_wordTex.clear();
}

void TrueTypeApp::exit() {
	releaseTextures();
}

void TrueTypeApp::setup() {
	spdlog::info("truetype - Roboto specimen");
	m_engine->setClearColor(0.05f, 0.05f, 0.05f, 1.0f);

	auto* packs = m_engine->getPackManager();
	if (!packs) {
		return;
	}
	packs->registerPack<rigkit::rigComponent>();
	packs->registerPack<rigkit::rigTrueType>();
	packs->registerPack<rigkit::rigImGui>();
	packs->initAll();
	packs->setupAll();

	m_loaded = rigkit::typeface::loadFace("Roboto-Regular", m_face);
	if (m_loaded) {
		const float scale = rigkit::typeface::scaleForPixelHeight(m_face, m_heroPx);
		rigkit::typeface::glyphOutline(m_face, 'A', scale, m_heroOutline);
		rigkit::typeface::faceVMetrics(m_face, m_heroPx, m_ascent, m_descent);
		rigkit::typeface::stampCodepoint(m_face, 'A', m_stampPx, m_stampCover);
		m_stampTex = uploadCover(m_stampCover);

		m_wordCovers.clear();
		m_wordAdvances.clear();
		m_wordTex.clear();
		int prev = 0;
		for (unsigned char ch : m_sample) {
			rigkit::typeface::GlyphCover cover;
			rigkit::typeface::stampCodepoint(m_face, ch, m_wordPx, cover);
			float adv = rigkit::typeface::advanceCodepoint(m_face, ch, m_wordPx);
			if (prev != 0) {
				adv += rigkit::typeface::kernCodepoints(m_face, prev, ch, m_wordPx);
			}
			m_wordTex.push_back(uploadCover(cover));
			m_wordCovers.push_back(std::move(cover));
			m_wordAdvances.push_back(adv);
			prev = ch;
		}
	}

	if (auto* mui = rigkit::rigImGui::mui(m_engine)) {
		if (auto* wm = mui->getWindowManager()) {
			wm->createWindow<SpecimenWindow>(this);
			wm->showWindow("Specimen");
			spdlog::info("truetype - Specimen window ready");
		}
	} else {
		spdlog::warn("truetype - no rigImGui::mui; Specimen window skipped");
	}

	if (const char* cap = std::getenv("RIGKIT_CAPTURE_PREVIEW")) {
		m_capture = (cap[0] != '\0' && cap[0] != '0');
	}
}

void TrueTypeApp::update(float) {
	++m_frames;
	if (!m_capture || !m_engine) {
		return;
	}
	if (m_frames == 90) {
		if (auto* mui = rigkit::rigImGui::mui(m_engine)) {
			mui->requestExportPng();
		}
	} else if (m_frames == 100) {
		if (GLFWwindow* win = m_engine->getWindow()) {
			glfwSetWindowShouldClose(win, GLFW_TRUE);
		}
	}
}
