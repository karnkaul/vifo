export module vifo.agent;

export import vifo.types;

import vifo.config;
import vifo.formatter;
import klib.log;

export namespace vifo {
class Agent {
  public:
	explicit Agent();

	bool dry_run{};
	bool noconfirm{};

  protected:
	[[nodiscard]] auto print_and_rename_manifest(Manifest manifest) const -> ExitCode;

	klib::log::Typed<Agent> m_log{};
};

class FormatAgent : public Agent {
  public:
	[[nodiscard]] static auto create(fs::path const& config_path = {}) -> Result<FormatAgent>;

	[[nodiscard]] auto identify_source(fs::path const& source_path, std::string_view imdb_id = {}) const -> ExitCode;

	[[nodiscard]] auto format_sources(std::span<fs::path const> source_paths, std::string_view imdb_id_override = {})
		-> ExitCode;
	[[nodiscard]] auto format_source(fs::path const& source_path, std::string_view imdb_id_override = {}) -> ExitCode {
		return format_sources({&source_path, 1}, imdb_id_override);
	}

	fs::path target_directory{};

  private:
	[[nodiscard]] auto format_directories(std::span<VideoDirectory const> directories,
										  std::string_view imdb_id_override) -> ExitCode;

	ConfigLoader m_config_loader{};
	std::unique_ptr<omdb::IService> m_omdb;
	std::shared_ptr<TitleDatabase> m_title_database;
	Formatter m_formatter;
};

class ReformatAgent : public Agent {
  public:
	[[nodiscard]] static auto create(std::string_view pattern) -> Result<ReformatAgent>;

	[[nodiscard]] auto reformat_path(fs::path const& path) -> ExitCode;

	ReformatFlag flags{ReformatFlag::All};
	bool recurse_into_source{};

  private:
	Reformatter m_reformatter;
};
} // namespace vifo
