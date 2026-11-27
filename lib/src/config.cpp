module vifo.config;

import klib.core;

namespace vifo {
namespace {
[[nodiscard]] auto get_default_config_directory() {
	static constexpr auto xdg_config_home_key_v = klib::CString{"XDG_CONFIG_HOME"};
	auto const xdg_config_home = klib::env::get_var(xdg_config_home_key_v);
	if (!xdg_config_home.as_view().empty()) {
		return fs::path{xdg_config_home.as_view()};
	}

	auto home = fs::path{klib::env::get_var("HOME").as_view()};
	if (home.empty()) {
		home = fs::current_path();
	}

	auto ret = home / ".config";
	if (!fs::exists(ret)) {
		auto err = std::error_code{};
		if (!fs::create_directories(ret, err)) {
			ret = std::move(home);
		}
	}

	return ret;
}

void from_json(dj::Json const& json, MovieTemplate& out) {
	if (auto const& directory = json.at("directory")) {
		from_json(directory, out.directory);
	}
	if (auto const& video = json.at("video")) {
		from_json(video, out.video);
	}
}

void from_json(dj::Json const& json, SeriesTemplate& out) {
	if (auto const& directory = json.at("season_directory")) {
		from_json(directory, out.season_directory);
	}
	if (auto const& directory = json.at("series_directory")) {
		from_json(directory, out.series_directory);
	}
	if (auto const& video = json.at("titled_video")) {
		from_json(video, out.titled_video);
	}
	if (auto const& video = json.at("untitled_video")) {
		from_json(video, out.untitled_video);
	}
}

void from_json(dj::Json const& json, SubtitleTemplate& out) {
	auto const& source = [&] -> dj::Json const& {
		if (json.is_string()) {
			return json;
		}
		return json["file"];
	}();
	if (source) {
		from_json(source, out.file);
	}
}

void from_json(dj::Json const& json, Templates& out) {
	if (auto const& movie = json.at("movie")) {
		from_json(movie, out.movie);
	}
	if (auto const& series = json.at("series")) {
		from_json(series, out.series);
	}
	if (auto const& subtitle = json.at("subtitle")) {
		from_json(subtitle, out.subtitle);
	}
}
} // namespace

auto ConfigLoader::try_load(fs::path const& custom_path) -> bool {
	if (!try_load_json(custom_path)) {
		return false;
	}

	populate_config();
	m_log.info("Config loaded from: {}", m_source.generic_string());

	return true;
}

auto ConfigLoader::try_load_json(fs::path const& path) -> bool {
	if (!path.empty()) {
		if (load_json(path)) {
			return true;
		}
		m_log.warn("Failed to load custom config from: {}", path.generic_string());
	}

	static constexpr auto default_filenames_v = std::array{
		"vifo_config.jsonc",
		"vifo_config.json",
	};

	auto const load_any = [this](fs::path const& parent) {
		return std::ranges::any_of(default_filenames_v, [&](std::string_view const filename) {
			return load_json(parent / filename);
		});
	};

	auto parent = get_default_config_directory();
	if (load_any(parent)) {
		return true;
	}
	parent = fs::current_path();
	if (load_any(parent)) {
		return true;
	}

	m_log.warn("Failed to load default config");
	return false;
}

auto ConfigLoader::load_json(fs::path path) -> bool {
	auto result = dj::Json::from_file(path.generic_string());
	if (!result) {
		return false;
	}

	m_source = std::move(path);
	m_json = std::move(*result);
	return true;
}

void ConfigLoader::populate_config() {
	if (auto const& omdb_api_token = m_json.at("omdb_api_token")) {
		from_json(omdb_api_token, config.omdb_api_token);
	}
	if (auto const& templates = m_json.at("templates")) {
		from_json(templates, config.templates);
	}
}
} // namespace vifo
