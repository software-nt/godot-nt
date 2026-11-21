#include "export.h"

#include "export_plugin.h"

#include "platform/win_nt6/logo.gen.h"

void register_win_nt6_exporter() {
	Ref<EditorExportPlatformWindowsNT6> platform;
	platform.instance();

	const Ref<Image> img = memnew(Image(_win_nt6_logo));
	Ref<ImageTexture> logo;
	logo.instance();
	logo->create_from_image(img);
	platform->set_logo(logo);
	platform->set_name("Windows 7/8/8.1/10");
	platform->set_extension("exe");
	const char *const architectures[] = { "x86_64", "x86_32", "arm64", "arm32" };
	for (unsigned int i = 0; i < sizeof(architectures) / sizeof(architectures[0]); i++) {
		platform->set_release_files(architectures[i], platform->get_template_file_name("release", architectures[i]));
		platform->set_debug_files(architectures[i], platform->get_template_file_name("debug", architectures[i]));
	}
	platform->set_os_name("Windows");
	platform->add_platform_feature("win_nt6");

	EditorExport::get_singleton()->add_export_platform(platform);
}
