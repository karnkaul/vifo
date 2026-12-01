export module vifo.agent;

export import vifo.types;

import vifo.config;
import vifo.formatter;
import klib.log;

export namespace vifo {
class Agent {
  public:
	[[nodiscard]] static auto create(fs::path const& config_path = {}) -> Result<Agent>;

	[[nodiscard]] auto identify_source(fs::path const& source_path) const -> ExitCode;

	[[nodiscard]] auto rename_sources(std::span<fs::path const> source_paths) -> ExitCode;
	[[nodiscard]] auto rename_source(fs::path const& source_path) -> ExitCode {
		return rename_sources({&source_path, 1});
	}

	fs::path target_directory{};
	bool dry_run{};

  private:
	[[nodiscard]] auto rename_directories(std::span<VideoDirectory const> directories) -> ExitCode;
	[[nodiscard]] auto rename_manifest(Manifest const& manifest, EntryFlag entry_flags) -> ExitCode;

	klib::log::Typed<Agent> m_log{};

	ConfigLoader m_config_loader{};
	std::shared_ptr<TitleCache> m_title_cache;
	Formatter m_formatter;
};
} // namespace vifo
