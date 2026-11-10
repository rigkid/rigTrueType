#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include <glm/glm.hpp>

namespace rigkit {
namespace typeface {

/**
 * @brief Owned TrueType / OpenType bytes. No stb types on this surface.
 */
struct Face {
	std::vector<std::uint8_t> bytes;
};

/**
 * @brief Load @p nameOrPath as a file, then `fonts/` + name, then Roboto-Regular.
 * @return false when no readable face is found.
 */
bool loadFace(const std::string& nameOrPath, Face& out);

/**
 * @brief Load exactly the font file at @p path (no `fonts/` search, no fallback).
 * @return false when the file is missing or is not a readable face.
 */
bool loadFaceFile(const std::string& path, Face& out);

/**
 * @brief Glyph index for @p codepoint, or 0 when the face has no glyph for it.
 */
int glyphIndex(const Face& face, int codepoint);

struct GlyphCover {
	int xoff = 0;
	int yoff = 0;
	int w = 0;
	int h = 0;
	std::vector<std::uint8_t> a;
};

/**
 * @brief 8-bit coverage stamp for one code point at @p pixelHeight.
 * @details Empty @p out.a with true means a valid but unpainted glyph (space).
 */
bool stampCodepoint(const Face& face, int codepoint, float pixelHeight, GlyphCover& out);

/**
 * @brief Horizontal advance in the same units as @p pixelHeight.
 */
float advanceCodepoint(const Face& face, int codepoint, float pixelHeight);

/**
 * @brief Kerning in the same units as @p pixelHeight.
 */
float kernCodepoints(const Face& face, int a, int b, float pixelHeight);

/**
 * @brief Scale that maps font units onto @p pixelHeight.
 */
float scaleForPixelHeight(const Face& face, float pixelHeight);

/**
 * @brief Ascender / descender in the same units as @p pixelHeight (font y-up).
 */
bool faceVMetrics(const Face& face, float pixelHeight, float& ascent, float& descent);

enum class VertexKind : std::uint8_t { Move, Line, Quad, Cubic };

struct GlyphVertex {
	VertexKind kind = VertexKind::Move;
	glm::vec2 p{};
	glm::vec2 c1{};
	glm::vec2 c2{};
};

/**
 * @brief Glyph contours in document space relative to (0,0): x * scale, y flipped.
 * @return false when the face is empty or the glyph has no outline.
 */
bool glyphOutline(const Face& face, int codepoint, float scale, std::vector<GlyphVertex>& out);

/**
 * @brief Next UTF-8 code point. Advances @p p. Returns 0 at end or on invalid bytes.
 */
int nextUtf8(const char*& p, const char* end);

} // namespace typeface
} // namespace rigkit
