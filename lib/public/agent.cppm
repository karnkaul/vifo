export module vifo.agent;

export import vifo.types;

import vifo.config;
import vifo.formatter;
import klib.log;

export namespace vifo {
class Agent {
  public:
	struct ExecuteParams {
		fs::path source_path;

		fs::path target_directory{};
		bool dry_run{};
	};

	[[nodiscard]] static auto create(fs::path const& config_path = {}) -> Result<Agent>;

	auto execute(ExecuteParams const& params) -> ExitCode;

  private:
	klib::log::Typed<Agent> m_log{};

	ConfigLoader m_config_loader{};
	std::shared_ptr<TitleCache> m_title_cache;
	Formatter m_formatter;
};
} // namespace vifo
