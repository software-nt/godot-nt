/**************************************************************************/
/*  windows_nt_editor_theme.h                                             */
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

#pragma once

#include "scene/resources/theme.h"

class WindowsNTEditorTheme {
	struct Asset {
		const unsigned char *data;
		int size;
		int width;
		int height;
	};
	struct Style {
		float margins[4];
		int texture;
		int horizontal;
		int vertical;
	};
	enum ItemKind {
		ITEM_COLOR,
		ITEM_CONSTANT,
		ITEM_FONT_SIZE,
		ITEM_FONT,
		ITEM_ICON,
		ITEM_STYLE,
	};
	struct Item {
		const char *type;
		const char *name;
		Color color;
		int value;
		ItemKind kind;
	};

	static const Asset ASSETS[];
	static const Style STYLES[];
	static const Item ITEMS[];
	static const unsigned char FONT_DATA[];
	static Ref<Texture2D> _load_texture(const Asset &p_asset, const float p_scale);

public:
	static void apply(const Ref<Theme> &p_theme);
};
