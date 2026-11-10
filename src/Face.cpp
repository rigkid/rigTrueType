#include "Face.h"

#include "core/util/AppPaths.h"

#include <cmath>
#include <filesystem>
#include <fstream>
#include <iterator>

#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#include "stb_truetype.h"

namespace rigkit {
namespace typeface {
namespace {

bool initInfo(const Face& face, stbtt_fontinfo& info) {
	if (face.bytes.empty()) {
		return false;
	}
	const int off = stbtt_GetFontOffsetForIndex(face.bytes.data(), 0);
	return stbtt_InitFont(&info, face.bytes.data(), off) != 0;
}

bool readAll(const std::filesystem::path& path, std::vector<std::uint8_t>& out) {
	std::ifstream in(path, std::ios::binary);
	if (!in) {
		return false;
	}
	out.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
	return !out.empty();
}

bool loadFromPath(const std::filesystem::path& path, Face& out) {
	std::error_code ec;
	if (!std::filesystem::is_regular_file(path, ec)) {
		return false;
	}
	if (!readAll(path, out.bytes)) {
		return false;
	}
	stbtt_fontinfo info{};
	if (!initInfo(out, info)) {
		out.bytes.clear();
		return false;
	}
	return true;
}

std::filesystem::path robotoFallback() {
	namespace fs = std::filesystem;
	std::error_code ec;
	const fs::path shipped = fs::path(AppPaths::getFontsDir()) / "Roboto-Regular.ttf";
	if (fs::is_regular_file(shipped, ec)) {
		return shipped;
	}
	fs::path dir = fs::path(AppPaths::getExecutableDir());
	const fs::path rel = fs::path("data") / "fonts" / "Roboto-Regular.ttf";
	for (int i = 0; i < 8 && !dir.empty(); ++i) {
		if (fs::is_regular_file(dir / rel, ec)) {
			return dir / rel;
		}
		if (fs::is_regular_file(dir / "bin" / rel, ec)) {
			return dir / "bin" / rel;
		}
		dir = dir.parent_path();
	}
	return {};
}

} // namespace

bool loadFace(const std::string& nameOrPath, Face& out) {
	out.bytes.clear();
	namespace fs = std::filesystem;
	std::error_code ec;
	if (!nameOrPath.empty()) {
		if (loadFromPath(fs::path(nameOrPath), out)) {
			return true;
		}
		std::string file = nameOrPath;
		if (file.find('.') == std::string::npos) {
			file += ".ttf";
		}
		if (loadFromPath(fs::path(AppPaths::getFontsDir()) / file, out)) {
			return true;
		}
	}
	const fs::path roboto = robotoFallback();
	return !roboto.empty() && loadFromPath(roboto, out);
}

bool loadFaceFile(const std::string& path, Face& out) {
	out.bytes.clear();
	if (path.empty()) {
		return false;
	}
	return loadFromPath(std::filesystem::path(path), out);
}

int glyphIndex(const Face& face, int codepoint) {
	stbtt_fontinfo info{};
	if (!initInfo(face, info)) {
		return 0;
	}
	return stbtt_FindGlyphIndex(&info, codepoint);
}

float scaleForPixelHeight(const Face& face, float pixelHeight) {
	stbtt_fontinfo info{};
	if (!initInfo(face, info) || pixelHeight <= 0.f) {
		return 0.f;
	}
	return stbtt_ScaleForPixelHeight(&info, pixelHeight);
}

bool faceVMetrics(const Face& face, float pixelHeight, float& ascent, float& descent) {
	ascent = 0.f;
	descent = 0.f;
	stbtt_fontinfo info{};
	if (!initInfo(face, info)) {
		return false;
	}
	const float scale = scaleForPixelHeight(face, pixelHeight);
	int a = 0;
	int d = 0;
	stbtt_GetFontVMetrics(&info, &a, &d, nullptr);
	ascent = static_cast<float>(a) * scale;
	descent = static_cast<float>(d) * scale;
	return true;
}

bool stampCodepoint(const Face& face, int codepoint, float pixelHeight, GlyphCover& out) {
	out = {};
	stbtt_fontinfo info{};
	if (!initInfo(face, info)) {
		return false;
	}
	const float scale = scaleForPixelHeight(face, pixelHeight);
	if (scale <= 0.f) {
		return false;
	}
	int w = 0;
	int h = 0;
	int xoff = 0;
	int yoff = 0;
	unsigned char* bitmap =
		stbtt_GetCodepointBitmap(&info, scale, scale, codepoint, &w, &h, &xoff, &yoff);
	out.xoff = xoff;
	out.yoff = yoff;
	out.w = w;
	out.h = h;
	if (bitmap && w > 0 && h > 0) {
		out.a.assign(bitmap, bitmap + static_cast<size_t>(w) * static_cast<size_t>(h));
	}
	if (bitmap) {
		stbtt_FreeBitmap(bitmap, nullptr);
	}
	return true;
}

float advanceCodepoint(const Face& face, int codepoint, float pixelHeight) {
	stbtt_fontinfo info{};
	if (!initInfo(face, info)) {
		return 0.f;
	}
	const float scale = scaleForPixelHeight(face, pixelHeight);
	int adv = 0;
	stbtt_GetCodepointHMetrics(&info, codepoint, &adv, nullptr);
	return static_cast<float>(adv) * scale;
}

float kernCodepoints(const Face& face, int a, int b, float pixelHeight) {
	stbtt_fontinfo info{};
	if (!initInfo(face, info)) {
		return 0.f;
	}
	const float scale = scaleForPixelHeight(face, pixelHeight);
	return static_cast<float>(stbtt_GetCodepointKernAdvance(&info, a, b)) * scale;
}

bool glyphOutline(const Face& face, int codepoint, float scale, std::vector<GlyphVertex>& out) {
	out.clear();
	stbtt_fontinfo info{};
	if (!initInfo(face, info) || scale == 0.f) {
		return false;
	}
	stbtt_vertex* verts = nullptr;
	const int n = stbtt_GetCodepointShape(&info, codepoint, &verts);
	if (n <= 0 || !verts) {
		if (verts) {
			stbtt_FreeShape(&info, verts);
		}
		return false;
	}
	out.reserve(static_cast<size_t>(n));
	auto mapPt = [scale](int x, int y) {
		return glm::vec2{static_cast<float>(x) * scale, -static_cast<float>(y) * scale};
	};
	for (int i = 0; i < n; ++i) {
		const stbtt_vertex& v = verts[i];
		GlyphVertex g;
		g.p = mapPt(v.x, v.y);
		if (v.type == STBTT_vmove) {
			g.kind = VertexKind::Move;
		} else if (v.type == STBTT_vline) {
			g.kind = VertexKind::Line;
		} else if (v.type == STBTT_vcurve) {
			g.kind = VertexKind::Quad;
			g.c1 = mapPt(v.cx, v.cy);
		} else if (v.type == STBTT_vcubic) {
			g.kind = VertexKind::Cubic;
			g.c1 = mapPt(v.cx, v.cy);
			g.c2 = mapPt(v.cx1, v.cy1);
		} else {
			continue;
		}
		out.push_back(g);
	}
	stbtt_FreeShape(&info, verts);
	return !out.empty();
}

int nextUtf8(const char*& p, const char* end) {
	if (p >= end) {
		return 0;
	}
	const unsigned char c0 = static_cast<unsigned char>(*p++);
	if (c0 < 0x80) {
		return c0;
	}
	if ((c0 & 0xE0) == 0xC0 && p < end) {
		const unsigned char c1 = static_cast<unsigned char>(*p++);
		return ((c0 & 0x1F) << 6) | (c1 & 0x3F);
	}
	if ((c0 & 0xF0) == 0xE0 && p + 1 < end) {
		const unsigned char c1 = static_cast<unsigned char>(*p++);
		const unsigned char c2 = static_cast<unsigned char>(*p++);
		return ((c0 & 0x0F) << 12) | ((c1 & 0x3F) << 6) | (c2 & 0x3F);
	}
	if ((c0 & 0xF8) == 0xF0 && p + 2 < end) {
		const unsigned char c1 = static_cast<unsigned char>(*p++);
		const unsigned char c2 = static_cast<unsigned char>(*p++);
		const unsigned char c3 = static_cast<unsigned char>(*p++);
		return ((c0 & 0x07) << 18) | ((c1 & 0x3F) << 12) | ((c2 & 0x3F) << 6) | (c3 & 0x3F);
	}
	return 0;
}

} // namespace typeface
} // namespace rigkit
