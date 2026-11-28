export module vifo.agent;

export import vifo.types;

import vifo.config;
import vifo.formatter;
import klib.log;

export namespace vifo {
class Agent {
  public:
	[[nodiscard]] static auto create(fs::path const& config_path = {}) -> Result<Agent>;

	[[nodiscard]] auto get_format_scope() const -> FormatScope { return m_formatter.scope; }
	void set_format_scope(FormatScope const& scope) { m_formatter.scope = scope; }

	auto execute(fs::path const& path, bool dry_run) -> ExitCode;

  private:
	klib::log::Typed<Agent> m_log{};

	ConfigLoader m_config_loader{};
	std::shared_ptr<TitleCache> m_title_cache;
	Formatter m_formatter;
};
} // namespace vifo
