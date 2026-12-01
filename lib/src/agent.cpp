module vifo.agent;

import vifo.build_version;
import vifo.renamer;
import vifo.util;

namespace vifo {
namespace {
[[nodiscard]] auto serialize_flags(EntryFlag const flags) -> std::string {
	if (flags == EntryFlag::None) {
		return {};
	}
	auto ret = std::string{};
	if ((flags & EntryFlag::Duplicate) == EntryFlag::Duplicate) {
		ret.push_back('D');
	}
	if ((flags & EntryFlag::Exists) == EntryFlag::Exists) {
		ret.push_back('E');
	}
	return ret;
}

auto print_entries(std::span<RenameEntry const> entries, int next_number) -> int {
	for (auto const& entry : entries) {
		std::println("{}. {}+ {}", next_number, serialize_flags(entry.flags), entry.destination.generic_string());
		++next_number;
		std::println("  - {}", entry.source.generic_string());
	}
	return next_number;
}

void print_manifest(Manifest const& manifest) {
	auto const entry_list = util::to_entry_list(manifest.entries);
	auto next_number = 1;

	if (!manifest.orphans.empty()) {
		std::println("unformatted:");
		for (auto const& path : manifest.orphans) {
			std::println("{}. ? {}", next_number++, path.generic_string());
		}
		std::println("");
	}

	next_number = 1;
	for (auto const& directory : entry_list.directories) {
		std::println("{}", directory.prefix.generic_string());
		next_number = print_entries(directory.entries, next_number);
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

auto Agent::identify_source(fs::path const& source_path) const -> ExitCode {
	auto const inferred = util::parse_title_info(source_path);
	auto const omdb = m_title_cache->get_omdb_title(inferred);
	std::println("inferred:\n{}", util::to_table(inferred));
	if (!omdb) {
		std::println(std::cerr, "Failed to fetch OMDB Title");
		return to_exit_code(Error::Type::Identify);
	}
	std::println("omdb:\n{}", util::to_table(*omdb));
	return ExitCode::Success;
}

auto Agent::rename_sources(std::span<fs::path const> source_paths) -> ExitCode {
	if (source_paths.empty()) {
		m_log.warn("No source paths provided");
		return to_exit_code(Error::Type::Argument);
	}

	auto directories = std::vector<VideoDirectory>{};
	for (auto const& source_path : source_paths) {
		if (!fs::exists(source_path)) {
			m_log.error("Nonexistent source path: '{}'", source_path.generic_string());
			return to_exit_code(Error::Type::Argument);
		}

		auto directory = VideoDirectory::from_path(source_path);
		if (directory.files.empty()) {
			m_log.warn("No video files found in: '{}'", source_path.generic_string());
			continue;
		}

		directories.push_back(std::move(directory));
	}

	if (directories.empty()) {
		return to_exit_code(Error::Type::Argument);
	}

	return rename_directories(directories);
}

auto Agent::rename_directories(std::span<VideoDirectory const> directories) -> ExitCode {
	auto manifest = Manifest{};
	for (auto const& video_directory : directories) {
		auto directory_manifest = m_formatter.format_directory(video_directory, target_directory);
		manifest.entries.append_range(std::move(directory_manifest.entries));
		manifest.orphans.append_range(std::move(directory_manifest.orphans));
	}

	if (manifest.entries.empty()) {
		m_log.info("Nothing to format");
		return ExitCode::Success;
	}

	auto const entry_flags = util::set_entry_flags(manifest.entries);
	std::ranges::sort(manifest.entries, [](RenameEntry const& a, RenameEntry const& b) {
		return a.destination < b.destination;
	});

	print_manifest(manifest);

	if ((entry_flags & EntryFlag::Duplicate) != EntryFlag::None) {
		m_log.error("1 or more duplicate (D) destinations detected");
		return to_exit_code(Error::Type::DuplicateDestination);
	}

	if (dry_run) {
		return ExitCode::Success;
	}

	return rename_manifest(manifest, entry_flags);
}

auto Agent::rename_manifest(Manifest const& manifest, EntryFlag const entry_flags) -> ExitCode {
	if (!manifest.orphans.empty()) {
		m_log.warn("1 or more unformatted (?) files detected");
	}
	if ((entry_flags & EntryFlag::Exists) != EntryFlag::None) {
		m_log.warn("1 or more existing (E) destinations detected");
	}

	if (!util::prompt_confirmation("rename?")) {
		return to_exit_code(Error::Type::Aborted);
	}

	auto renamer = Renamer{};
	auto const report = renamer.perform_renames(manifest.entries);

	return report.exit_code;
}
} // namespace vifo
