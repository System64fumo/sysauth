#include "main.hpp"
#include "config.hpp"
#include "git_info.hpp"

#include <gtkmm/application.h>
#include <filesystem>
#include <dlfcn.h>

void load_libsysauth() {
	void* handle = dlopen("libsysauth.so", RTLD_LAZY);
	if (!handle) {
		std::fprintf(stderr,"Cannot open library: %s\n", dlerror());
		exit(1);
	}

	sysauth_create_ptr = (sysauth_create_func)dlsym(handle, "sysauth_create");

	if (!sysauth_create_ptr) {
		std::fprintf(stderr,"Cannot load symbols: %s\n", dlerror());
		dlclose(handle);
		exit(1);
	}
}

int main(int argc, char *argv[]) {
	#ifdef CONFIG_FILE
	config_parser config(std::string(INSTALL_PREFIX) + "/share/sys64/auth/config.conf");
	config_parser config_usr(std::string(getenv("HOME")) + "/.config/sys64/auth/config.conf");

	// Merge configs
	for (const auto& [key, nested_map] : config_usr.data)
		for (const auto& [inner_key, inner_value] : nested_map)
			config.data[key][inner_key] = inner_value;

	// Sanity check
	if (!config.available && !config_usr.available) {
		std::fprintf(stderr, "No config available, Cannot continue.\n");
		return 1;
	}
	else if (!config.available) {
		std::fprintf(stderr, "Default config is missing, This can't be good..\n");
	}
	#endif

	// Read launch arguments
	#ifdef CONFIG_RUNTIME
	while (true) {
		switch(getopt(argc, argv, "vh")) {
			case 'v':
				std::printf("Commit: %s\n", GIT_COMMIT_MESSAGE);
				std::printf("Date: %s\n", GIT_COMMIT_DATE);
				return 0;

			case 'h':
			default :
				std::printf("usage:\n");
				std::printf("  sysauth [argument...]:\n\n");
				std::printf("arguments:\n");
				std::printf("  -v	Prints version info\n");
				std::printf("  -h	Show this help message\n");
				return 0;

			case -1:
				break;
			}

			break;
	}
	#endif

	Glib::RefPtr<Gtk::Application> app = Gtk::Application::create("funky.sys64.sysauth");
	app->hold();

	load_libsysauth();
	sysauth *window = sysauth_create_ptr(config.data);
	(void)window;

	return app->run();
}
