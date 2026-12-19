/**************************************************************************/
/*  windows_nt_editor_theme.cpp                                           */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             GODOT ENGINE                               */
/*                        https://godotengine.org                         */
/**************************************************************************/
/* Copyright (c) 2014-present Godot Engine contributors (see AUTHORS.md). */
/* Copyright (c) 2007-2014 Juan Linietsky, Ariel Manzur.                  */
/*                                                                        */
/* Permission is hereby granted, free of charge, to any person obtaining  */
/* a copy of this software and associated documentation files (the        */
/* "Software"), to deal in the Software without restriction, including    */
/* without limitation the rights to use, copy, modify, merge, publish,    */
/* distribute, sublicense, and/or sell copies of the Software, and to     */
/* permit persons to whom the Software is furnished to do so, subject to  */
/* the following conditions:                                              */
/*                                                                        */
/* The above copyright notice and this permission notice shall be         */
/* included in all copies or substantial portions of the Software.        */
/*                                                                        */
/* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,        */
/* EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF     */
/* MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. */
/* IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY   */
/* CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,   */
/* TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE      */
/* SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.                 */
/**************************************************************************/

#include "windows_nt_editor_theme.h"

#include "core/io/image.h"
#include "editor/settings/editor_settings.h"
#include "editor/themes/editor_scale.h"
#include "editor/themes/windows_nt/windows_nt_theme.gen.h"
#include "scene/resources/font.h"
#include "scene/resources/image_texture.h"
#include "scene/resources/style_box_texture.h"

Ref<Texture2D> WindowsNTEditorTheme::_load_texture(const Asset &p_asset, const float p_scale) {
	Ref<Image> image;
	if (p_asset.width == 0) {
		ERR_FAIL_NULL_V(Image::_png_mem_loader_func, Ref<Texture2D>());
		image = Image::_png_mem_loader_func(p_asset.data, p_asset.size);
	} else {
		Vector<uint8_t> pixels;
		pixels.resize(p_asset.size);
		memcpy(pixels.ptrw(), p_asset.data, p_asset.size);
		image = Image::create_from_data(p_asset.width, p_asset.height, false, Image::FORMAT_RGBA8, pixels);
	}
	ERR_FAIL_COND_V(image.is_null() || image->is_empty(), Ref<Texture2D>());
	const int width = MAX(1, int(Math::round(image->get_width() * p_scale)));
	const int height = MAX(1, int(Math::round(image->get_height() * p_scale)));
	if (width != image->get_width() || height != image->get_height()) {
		image->resize(width, height, Image::INTERPOLATE_NEAREST);
	}
	return ImageTexture::create_from_image(image);
}

void WindowsNTEditorTheme::apply(const Ref<Theme> &p_theme) {
	// Keep rendering-method labels readable against the classic gray toolbar.
	const char *const renderer_colors[] = { "forward_plus_color", "mobile_color", "gl_compatibility_color", "fixed_function_color", "implicit_color" };
	for (const char *const color_name : renderer_colors) {
		p_theme->set_color(color_name, "Editor", p_theme->get_color(color_name, "Editor").darkened(0.6f));
	}
	// Keep the original 32-pixel icons at Godot's 200% icon size.
	// At 100% and other scales, nearest-neighbor resizing keeps pixel edges sharp.
	const float asset_scale = EDSCALE * 0.5f;
	const int font_size = int(EDITOR_GET("interface/editor/fonts/main_font_size")) * EDSCALE;
	Ref<Font> original_font = p_theme->get_font("main", "EditorFonts");
	Ref<FontFile> font;
	font.instantiate();
	font->set_data_ptr(FONT_DATA, sizeof(FONT_DATA));
	font->set_antialiasing(TextServer::FONT_ANTIALIASING_GRAY);
	font->set_hinting(TextServer::HINTING_LIGHT);
	font->set_subpixel_positioning(TextServer::SUBPIXEL_POSITIONING_DISABLED);
	TypedArray<Font> fallbacks;
	fallbacks.push_back(original_font);
	font->set_fallbacks(fallbacks);
	p_theme->set_default_font(font);
	p_theme->set_default_font_size(font_size);
	p_theme->set_font("main", "EditorFonts", font);
	Ref<FontVariation> bold;
	bold.instantiate();
	bold->set_base_font(font);
	bold->set_variation_embolden(1.2);
	p_theme->set_font("bold", "EditorFonts", bold);
	p_theme->set_font("title", "EditorFonts", bold);

	Vector<Ref<Texture2D>> textures;
	textures.resize(sizeof(ASSETS) / sizeof(Asset));
	for (int i = 0; i < textures.size(); i++) {
		textures.write[i] = _load_texture(ASSETS[i], asset_scale);
	}
	Vector<Ref<StyleBox>> styles;
	styles.resize(sizeof(STYLES) / sizeof(Style));
	for (int i = 0; i < styles.size(); i++) {
		const Style &data = STYLES[i];
		if (data.texture < 0) {
			styles.write[i] = Ref<StyleBoxEmpty>(memnew(StyleBoxEmpty));
		} else {
			Ref<StyleBoxTexture> box(memnew(StyleBoxTexture));
			box->set_texture(textures[data.texture]);
			for (int side = 0; side < 4; side++) {
				box->set_texture_margin(Side(side), Math::round(data.margins[side] * asset_scale));
			}
			box->set_h_axis_stretch_mode(StyleBoxTexture::AxisStretchMode(data.horizontal));
			box->set_v_axis_stretch_mode(StyleBoxTexture::AxisStretchMode(data.vertical));
			styles.write[i] = box;
		}
	}
	for (unsigned int i = 0; i < sizeof(ITEMS) / sizeof(Item); i++) {
		const Item &item = ITEMS[i];
		const StringName type = item.type;
		const StringName name = item.name;
		switch (item.kind) {
			case ITEM_COLOR: {
				p_theme->set_color(name, type, item.color);
			} break;
			case ITEM_CONSTANT: {
				p_theme->set_constant(name, type, int(Math::round(item.value * asset_scale)));
			} break;
			case ITEM_FONT_SIZE: {
				p_theme->set_font_size(name, type, font_size);
			} break;
			case ITEM_FONT: {
				p_theme->set_font(name, type, font);
			} break;
			case ITEM_ICON: {
				if (textures[item.value].is_valid()) {
					p_theme->set_icon(name, type, textures[item.value]);
				}
			} break;
			case ITEM_STYLE: {
				p_theme->set_stylebox(name, type, styles[item.value]);
			} break;
		}
	}
	// Code editors retain the configured monospace font and independent font size.
	p_theme->set_font("font", "CodeEdit", p_theme->get_font("source", "EditorFonts"));
	p_theme->set_font_size("font_size", "CodeEdit", p_theme->get_font_size("source_size", "EditorFonts"));
	// The source omits this color; keep selected input text readable on navy.
	p_theme->set_color("font_selected_color", "LineEdit", Color(1, 1, 1));
	p_theme->set_icon("Camera3D", "EditorIcons", p_theme->get_icon("Camera", "EditorIcons"));
}
