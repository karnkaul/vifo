export module vifo.renamer;

export import vifo.types;

import klib.log;

export namespace vifo {
class Renamer {
  public:
	[[nodiscard]] auto perform_rename(fs::path const& source, fs::path const& destination) const -> ExitCode;
	[[nodiscard]] auto perform_renames(std::span<RenameEntry const> entries) const -> Report;

  private:
	[[nodiscard]] auto handle_error(Error::Type type, fs::path const& path) const -> ExitCode;

	klib::log::Typed<Renamer> m_log{};
};
} // namespace vifo
