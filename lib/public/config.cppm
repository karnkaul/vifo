export module vifo.config;

export import vifo.types;

import klib.log;
import djson;

export namespace vifo {
namespace fs = std::filesystem;

struct Config {
	std::string_view omdb_api_token{};
	Templates templates{};
};

class ConfigLoader {
  public:
	[[nodiscard]] auto get_source() const -> fs::path const& { return m_source; }
	auto try_load(fs::path const& custom_path = {}) -> bool;

	Config config{};

  private:
	auto try_load_json(fs::path const& path) -> bool;
	auto load_json(fs::path path) -> bool;
	void populate_config();

	klib::log::Tagged m_log{"ConfigLoader"};

	dj::Json m_json{};
	fs::path m_source{};
};
} // namespace vifo
