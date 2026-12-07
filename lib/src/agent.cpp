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
		std::println("{}. {}\n  + {}", next_number, serialize_flags(entry.flags), entry.destination.generic_string());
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

Agent::Agent() { m_log.info("vifo {}", build_version_str); }

auto Agent::print_and_rename_manifest(Manifest manifest) const -> ExitCode {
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

	if (!manifest.orphans.empty()) {
		m_log.warn("1 or more unformatted (?) files detected");
	}
	if ((entry_flags & EntryFlag::Exists) != EntryFlag::None) {
		m_log.warn("1 or more existing (E) destinations detected");
	}

	if (noconfirm) {
		m_log.info("Skpping rename confirmation");
	} else if (!util::prompt_confirmation("rename?")) {
		return to_exit_code(Error::Type::Aborted);
	}

	auto renamer = Renamer{};
	auto const report = renamer.perform_renames(manifest.entries);

	return report.exit_code;
}

auto FormatAgent::create(fs::path const& config_path) -> Result<FormatAgent> {
	auto ret = FormatAgent{};
	if (!ret.m_config_loader.try_load(config_path)) {
		return to_error(Error::Type::Argument, "Failed to load Config");
	}

	ret.m_omdb = omdb::IService::create(std::string{ret.m_config_loader.config.omdb_api_token});
	ret.m_title_database = std::make_shared<TitleDatabase>(*ret.m_omdb);

	return Formatter::create(ret.m_title_database, ret.m_config_loader.config.templates)
		.transform([&](Formatter formatter) {
			ret.m_formatter = std::move(formatter);
			return std::move(ret);
		});
}

auto FormatAgent::identify_source(fs::path const& source_path, std::string_view const imdb_id) const -> ExitCode {
	auto const inferred = util::parse_title_info(source_path);
	auto const omdb = m_title_database->get_omdb_title(inferred, imdb_id);
	std::println("inferred:\n{}", util::to_table(inferred));
	if (!omdb) {
		std::println(std::cerr, "Failed to fetch OMDB Title");
		return to_exit_code(Error::Type::Identify);
	}
	std::println("omdb:\n{}", util::to_table(*omdb));
	return ExitCode::Success;
}

auto FormatAgent::format_sources(std::span<fs::path const> source_paths, std::string_view const imdb_id_override)
	-> ExitCode {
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

	return format_directories(directories, imdb_id_override);
}

auto FormatAgent::format_directories(std::span<VideoDirectory const> directories,
									 std::string_view const imdb_id_override) -> ExitCode {
	m_formatter.imdb_id_override = imdb_id_override;
	auto manifest = m_formatter.format_directories(directories, target_directory);

	if (manifest.entries.empty()) {
		m_log.info("Nothing to format");
		return ExitCode::Success;
	}

	return print_and_rename_manifest(std::move(manifest));
}

auto ReformatAgent::create(std::string_view const pattern) -> Result<ReformatAgent> {
	auto ret = ReformatAgent{};
	return Reformatter::create(pattern).transform([&ret](Reformatter reformatter) {
		ret.m_reformatter = std::move(reformatter);
		return std::move(ret);
	});
}

auto ReformatAgent::reformat_path(fs::path const& path) -> ExitCode {
	m_reformatter.flags = flags;
	auto manifest = m_reformatter.reformat_path(path);

	if (manifest.entries.empty()) {
		m_log.info("Nothing to reformat");
		return ExitCode::Success;
	}

	return print_and_rename_manifest(std::move(manifest));
}
} // namespace vifo
