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
#include <cstdlib>
#include <spdlog/spdlog.h>
#include <vector>

namespace {

class GlyphWindow : public rigkit::ImGuiPanel {
  public:
	explicit GlyphWindow(TrueTypeApp* app)
		: ImGuiPanel("Glyph", ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoDocking |
							   ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollbar),
		  m_app(app) {}

	void render() override {
		if (!isVisible()) {
			return;
		}
		const ImGuiViewport* vp = ImGui::GetMainViewport();
		const ImVec2 pad = ImGui::GetStyle().DisplayWindowPadding;
		ImGui::SetNextWindowPos(ImVec2(vp->WorkPos.x + pad.x, vp->WorkPos.y + pad.y),
								ImGuiCond_FirstUseEver);
		ImGui::SetNextWindowSize(ImVec2(std::max(360.f, vp->WorkSize.x - pad.x * 2.f),
										std::max(280.f, vp->WorkSize.y - pad.y * 2.f)),
								 ImGuiCond_FirstUseEver);
		ImGuiPanel::render();
	}

  protected:
	void renderContents() override {
		if (!m_app) {
			return;
		}
		if (!m_app->loaded()) {
			ImGui::TextDisabled("no face");
			return;
		}
		const auto& cover = m_app->cover();
		ImGui::TextDisabled("typeface::stampCodepoint + glyphOutline");
		ImGui::Spacing();
		ImGui::Text("stamp  %d x %d  outline verts %d", cover.w, cover.h,
					static_cast<int>(m_app->outline().size()));

		const ImVec2 origin = ImGui::GetCursorScreenPos();
		const float px = 4.f;
		const float stampW = static_cast<float>(cover.w) * px;
		const float stampH = static_cast<float>(cover.h) * px;
		ImGui::InvisibleButton("stamp", ImVec2(std::max(stampW, 8.f), std::max(stampH, 8.f)));
		ImDrawList* dl = ImGui::GetWindowDrawList();
		dl->AddRectFilled(origin, ImVec2(origin.x + stampW, origin.y + stampH),
						  ImGui::GetColorU32(ImGuiCol_ChildBg));
		for (int y = 0; y < cover.h; ++y) {
			for (int x = 0; x < cover.w; ++x) {
				const unsigned char a = cover.a[static_cast<size_t>(y * cover.w + x)];
				if (a == 0) {
					continue;
				}
				const ImU32 col = IM_COL32(240, 230, 210, a);
				dl->AddRectFilled(ImVec2(origin.x + static_cast<float>(x) * px,
										 origin.y + static_cast<float>(y) * px),
								  ImVec2(origin.x + static_cast<float>(x + 1) * px,
										 origin.y + static_cast<float>(y + 1) * px),
								  col);
			}
		}

		ImGui::Spacing();
		const ImVec2 outOrigin = ImGui::GetCursorScreenPos();
		ImGui::InvisibleButton("outline", ImVec2(280.f, 160.f));
		std::vector<ImVec2> pts;
		auto flush = [&]() {
			if (pts.size() >= 2) {
				dl->AddPolyline(pts.data(), static_cast<int>(pts.size()),
								ImGui::GetColorU32(ImGuiCol_CheckMark), ImDrawFlags_None, 1.5f);
			}
			pts.clear();
		};
		const float ox = outOrigin.x + 24.f;
		const float oy = outOrigin.y + 120.f;
		for (const auto& v : m_app->outline()) {
			const ImVec2 p(ox + v.p.x, oy - v.p.y);
			if (v.kind == rigkit::typeface::VertexKind::Move) {
				flush();
				pts.push_back(p);
			} else {
				pts.push_back(p);
			}
		}
		flush();
	}

  private:
	TrueTypeApp* m_app = nullptr;
};

} // namespace

void TrueTypeApp::setup() {
	spdlog::info("truetype - stamp Roboto A");
	m_engine->setClearColor(0.09f, 0.10f, 0.12f, 1.0f);

	auto* packs = m_engine->getPackManager();
	if (!packs) {
		return;
	}
	packs->registerPack<rigkit::rigComponent>();
	packs->registerPack<rigkit::rigTrueType>();
	packs->registerPack<rigkit::rigImGui>();
	packs->initAll();
	packs->setupAll();

	rigkit::typeface::Face face;
	m_loaded = rigkit::typeface::loadFace("Roboto-Regular", face);
	if (m_loaded) {
		rigkit::typeface::stampCodepoint(face, 'A', 48.f, m_cover);
		const float scale = rigkit::typeface::scaleForPixelHeight(face, 96.f);
		rigkit::typeface::glyphOutline(face, 'A', scale, m_outline);
	}

	if (auto* ui = m_engine->getUiManager()) {
		auto* mui = dynamic_cast<rigkit::Mui*>(ui);
		if (auto* wm = mui ? mui->getWindowManager() : nullptr) {
			wm->createWindow<GlyphWindow>(this);
			wm->showWindow("Glyph");
		}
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
	if (m_frames == 40) {
		if (auto* mui = dynamic_cast<rigkit::Mui*>(m_engine->getUiManager())) {
			mui->requestExportPng();
		}
	} else if (m_frames == 45) {
		if (GLFWwindow* win = m_engine->getWindow()) {
			glfwSetWindowShouldClose(win, GLFW_TRUE);
		}
	}
}
