export module vifo.agent;

export import vifo.types;

import vifo.config;
import vifo.formatter;
import klib.log;

export namespace vifo {
class Agent {
  public:
	[[nodiscard]] static auto create(fs::path const& config_path = {}) -> Result<Agent>;

	[[nodiscard]] auto identify_source(fs::path const& source_path, std::string_view imdb_id = {}) const -> ExitCode;

	[[nodiscard]] auto format_sources(std::span<fs::path const> source_paths, std::string_view imdb_id_override = {})
		-> ExitCode;
	[[nodiscard]] auto format_source(fs::path const& source_path, std::string_view imdb_id_override = {}) -> ExitCode {
		return format_sources({&source_path, 1}, imdb_id_override);
	}

	fs::path target_directory{};

	bool dry_run{};
	bool noconfirm{};

  private:
	explicit Agent();

	[[nodiscard]] auto print_and_rename_manifest(Manifest manifest) const -> ExitCode;

	[[nodiscard]] auto format_directories(std::span<VideoDirectory const> directories,
										  std::string_view imdb_id_override) -> ExitCode;

	klib::log::Typed<Agent> m_log{};

	ConfigLoader m_config_loader{};
	std::unique_ptr<omdb::IService> m_omdb;
	std::shared_ptr<TitleDatabase> m_title_database;
	Formatter m_formatter;
};
} // namespace vifo
