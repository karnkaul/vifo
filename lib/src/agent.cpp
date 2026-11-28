module vifo.agent;

import vifo.build_version;
import vifo.renamer;
import vifo.util;

namespace vifo {
namespace {
void print_entries(std::span<RenameEntry const> entries, int const width) {
	for (auto const& entry : entries) {
		std::println("{: >{}}+ {}", ' ', width, entry.destination.generic_string());
		std::println("{: >{}}- {}", ' ', width, entry.source.generic_string());
	}
}
} // namespace

auto Agent::create(fs::path const& config_path) -> Result<Agent> {
	auto ret = Agent{};
	if (!ret.m_config_loader.try_load(config_path)) {
		return to_error(Error::Type::Argument, "Failed to load Config");
	}

	ret.m_title_cache = std::make_shared<TitleCache>(std::string{ret.m_config_loader.config.omdb_api_token});

	return Formatter::create(ret.m_title_cache, ret.m_config_loader.config.templates)
		.transform([&](Formatter formatter) {
			ret.m_formatter = std::move(formatter);
			ret.m_log.info("vifo {}", build_version_str);
			return std::move(ret);
		});
}

auto Agent::execute(fs::path const& path, bool const dry_run) -> ExitCode {
	auto const video_directory = VideoDirectory::from_path(path);
	if (video_directory.files.empty()) {
		m_log.warn("No video files found in: '{}'", path.generic_string());
		return to_exit_code(Error::Type::Argument);
	}

	auto manifest = m_formatter.format_directory(video_directory);
	if (manifest.entries.empty()) {
		m_log.info("Nothing to format");
		return ExitCode::Success;
	}

	std::println("{}/:", manifest.root_directory.generic_string());

	auto const entry_list = util::to_entry_list(manifest);
	print_entries(entry_list.entries, 2);
	for (auto const& directory : entry_list.directories) {
		std::println("  {}/", directory.prefix.generic_string());
		print_entries(directory.entries, 4);
	}

	for (auto const& path : manifest.orphans) {
		std::println("? {}", path.generic_string());
	}

	if (dry_run) {
		return ExitCode::Success;
	}

	if (!manifest.orphans.empty()) {
		m_log.warn("1 or more orphaned files detected");
	}

	if (!util::prompt_confirmation("rename?")) {
		return to_exit_code(Error::Type::Aborted);
	}

	auto renamer = Renamer{};
	auto const report = renamer.perform_renames(std::move(manifest));

	return report.exit_code;
}
} // namespace vifo
