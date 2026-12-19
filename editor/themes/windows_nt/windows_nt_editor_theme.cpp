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

#include "core/image.h"
#include "editor/editor_scale.h"
#include "editor/editor_settings.h"
#include "modules/modules_enabled.gen.h"
#include "scene/resources/style_box.h"
#ifdef MODULE_FREETYPE_ENABLED
#include "scene/resources/dynamic_font.h"
#endif // MODULE_FREETYPE_ENABLED

#include "windows_nt_theme.gen.h"

Ref<Texture> WindowsNTEditorTheme::_load_texture(const Asset &p_asset, const float p_scale) {
	Ref<Image> image;
	if (p_asset.width == 0) {
		ERR_FAIL_NULL_V(Image::_png_mem_loader_func, Ref<Texture>());
		image = Image::_png_mem_loader_func(p_asset.data, p_asset.size);
	} else {
		PoolByteArray pixels;
		pixels.resize(p_asset.size);
		{
			PoolByteArray::Write write = pixels.write();
			memcpy(write.ptr(), p_asset.data, p_asset.size);
		}
		image.instance();
		image->create(p_asset.width, p_asset.height, false, Image::FORMAT_RGBA8, pixels);
	}
	ERR_FAIL_COND_V(image.is_null() || image->empty(), Ref<Texture>());
	const int width = MAX(1, int(Math::round(image->get_width() * p_scale)));
	const int height = MAX(1, int(Math::round(image->get_height() * p_scale)));
	if (width != image->get_width() || height != image->get_height()) {
		image->resize(width, height, Image::INTERPOLATE_NEAREST);
	}
	Ref<ImageTexture> texture(memnew(ImageTexture));
	texture->create_from_image(image, 0);
	return texture;
}

void WindowsNTEditorTheme::apply(Ref<Theme> p_theme) {
	p_theme->set_meta("windows_nt_style", true);
	// Keep the original 32-pixel icons at Godot's 200% icon size.
	// At 100% and other scales, nearest-neighbor resizing keeps pixel edges sharp.
	const float asset_scale = EDSCALE * 0.5f;
	Ref<Font> font = p_theme->get_font("main", "EditorFonts");
#ifdef MODULE_FREETYPE_ENABLED
	Ref<DynamicFont> original_font = font;
	Ref<DynamicFontData> font_data(memnew(DynamicFontData));
	font_data->set_font_ptr(FONT_DATA, sizeof(FONT_DATA));
	font_data->set_antialiased(true);
	font_data->set_hinting(DynamicFontData::HINTING_LIGHT);
	Ref<DynamicFont> dynamic_font(memnew(DynamicFont));
	dynamic_font->set_font_data(font_data);
	dynamic_font->set_size(int(EDITOR_GET("interface/editor/main_font_size")) * EDSCALE);
	if (original_font.is_valid()) {
		dynamic_font->add_fallback(original_font->get_font_data());
		for (int i = 0; i < original_font->get_fallback_count(); i++) {
			dynamic_font->add_fallback(original_font->get_fallback(i));
		}
	}
	font = dynamic_font;
#endif // MODULE_FREETYPE_ENABLED
	p_theme->set_default_theme_font(font);
	p_theme->set_font("main", "EditorFonts", font);
	p_theme->set_font("bold", "EditorFonts", font);
	p_theme->set_font("title", "EditorFonts", font);

	Vector<Ref<Texture>> textures;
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
				box->set_margin_size(Margin(side), Math::round(data.margins[side] * asset_scale));
			}
			box->set_h_axis_stretch_mode(StyleBoxTexture::AxisStretchMode(data.horizontal));
			box->set_v_axis_stretch_mode(StyleBoxTexture::AxisStretchMode(data.vertical));
			styles.write[i] = box;
		}
	}
	for (unsigned int i = 0; i < sizeof(ITEMS) / sizeof(Item); i++) {
		const Item &item = ITEMS[i];
		String type = item.type;
		String name = item.name;
		// Godot 3's controls use different theme keys for the same visual states.
		if (type == "TabBar") {
			type = "Tabs";
		} else if (type == "Window") {
			type = "WindowDialog";
		} else if (type == "CodeEdit") {
			type = "TextEdit";
		}
		if (item.kind == ITEM_COLOR) {
			if ((type == "Tabs" || type == "TabContainer") && name == "font_selected_color") {
				name = "font_color_fg";
			} else if ((type == "Tabs" || type == "TabContainer") && name == "font_unselected_color") {
				name = "font_color_bg";
			} else if (name.begins_with("font_") && name.ends_with("_color") && name != "font_color") {
				name = "font_color_" + name.substr(5, name.length() - 11);
			} else if (type == "TextEdit" && name == "caret_color") {
				name = "cursor_color";
			}
		} else if (item.kind == ITEM_STYLE) {
			if ((type == "Tabs" || type == "TabContainer") && name == "tab_selected") {
				name = "tab_fg";
			} else if ((type == "Tabs" || type == "TabContainer") && name == "tab_unselected") {
				name = "tab_bg";
			} else if ((type == "Tree" || type == "ItemList") && name == "panel") {
				name = "bg";
			} else if (type == "ItemList" && name == "focus") {
				name = "bg_focus";
			} else if (type == "ProgressBar" && name == "background") {
				name = "bg";
			} else if (type == "ProgressBar" && name == "fill") {
				name = "fg";
			} else if (type == "WindowDialog" && name == "embedded_border") {
				name = "panel";
			}
		}

		switch (item.kind) {
			case ITEM_COLOR: {
				p_theme->set_color(name, type, item.color);
			} break;
			case ITEM_CONSTANT: {
				p_theme->set_constant(name, type, int(Math::round(item.value * asset_scale)));
			} break;
			case ITEM_FONT_SIZE: {
				// In 3.x the DynamicFont itself carries the configured size.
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
	// The source omits this color; keep selected input text readable on navy.
	p_theme->set_color("font_color_selected", "LineEdit", Color(1, 1, 1));
	// ToolButton has its own theme entries in 3.x; 4.x uses flat Buttons instead.
	const char *button_styles[] = { "normal", "hover", "pressed", "disabled", "focus" };
	for (unsigned int i = 0; i < sizeof(button_styles) / sizeof(button_styles[0]); i++) {
		p_theme->set_stylebox(button_styles[i], "ToolButton", p_theme->get_stylebox(button_styles[i], "Button"));
	}
	p_theme->set_font("font", "ToolButton", font);
	p_theme->set_color("font_color", "ToolButton", Color(0, 0, 0));
	p_theme->set_color("font_color_hover", "ToolButton", Color(0, 0, 0));
	p_theme->set_color("font_color_pressed", "ToolButton", Color(0, 0, 0));
	p_theme->set_color("font_color_focus", "ToolButton", Color(0, 0, 0));
	p_theme->set_icon("DynamicFont", "EditorIcons", p_theme->get_icon("FontFile", "EditorIcons"));
}
