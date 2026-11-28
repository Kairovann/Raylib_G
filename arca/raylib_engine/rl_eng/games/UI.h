#pragma once

#include "raylib.h"

// Shared text helper functions.
// Call UI::Init() after InitWindow().
namespace UI {

inline Font font{};
inline bool customFont = false;

// Load the custom font if it exists.
inline void Init() {

    const char* path = "assets/FiraCode.ttf";

    customFont = false;

    if (FileExists(path)) {

        Font f = LoadFontEx(path, 32, nullptr, 0);

        if (f.texture.id != 0 &&
            f.texture.id != GetFontDefault().texture.id) {

            font = f;
            customFont = true;

            SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
        }
    }

    // Use the default font if the custom font was not loaded.
    if (customFont == false) {
        font = GetFontDefault();
    }
}

// Unload the custom font when the program closes.
inline void Shutdown() {

    if (customFont == true) {
        UnloadFont(font);
    }
}

// Calculate the spacing between characters.
inline float Spacing(float size) {

    if (customFont == true) {
        return 0.0f;
    }

    return size / 10.0f;
}

// Draw text on the screen.
inline void Text(const char* s, float x, float y, float size, Color c) {

    DrawTextEx(font, s, {x, y}, size, Spacing(size), c);
}

// Calculate the width of a text string.
inline float Width(const char* s, float size) {

    return MeasureTextEx(font, s, size, Spacing(size)).x;
}

// Draw text in the center of a given position.
inline void TextCentered(const char* s, float cx, float y, float size, Color c) {

    float textWidth = Width(s, size);

    float x = cx - textWidth * 0.5f;

    Text(s, x, y, size, c);
}

// Draw text with a shadow effect.
inline void TextShadow(const char* s, float cx, float y, float size, Color c) {

    // Draw the shadow slightly behind the text.
    Color shadowColor = Color{0, 0, 0, 160};

    TextCentered(s, cx + 2.0f, y + 2.0f, size, shadowColor);

    // Draw the actual text on top of the shadow.
    TextCentered(s, cx, y, size, c);
}

} // namespace UI
