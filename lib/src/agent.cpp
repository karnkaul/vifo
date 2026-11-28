module vifo.agent;

import vifo.build_version;
import vifo.renamer;
import vifo.util;

namespace vifo {
namespace {
struct SplitPaths {
	fs::path common_ancestor;
	fs::path src_suffix;
	fs::path dst_suffix;
};

[[nodiscard]] auto split_common_ancestor(fs::path const& src, fs::path const& dst) -> SplitPaths {
	// Normalize lexical dot/dot-dot components first so "./a/b" matches "a/b"
	auto const norm_src = src.lexically_normal();
	auto const norm_dst = dst.lexically_normal();

	auto const [it_src, it_dst] = std::ranges::mismatch(norm_src, norm_dst);

	auto common = fs::path{};
	for (auto it = norm_src.begin(); it != it_src; ++it) {
		common /= *it;
	}

	auto src_rem = fs::path{};
	for (auto it = it_src; it != norm_src.end(); ++it) {
		src_rem /= *it;
	}

	auto dst_rem = fs::path{};
	for (auto it = it_dst; it != norm_dst.end(); ++it) {
		dst_rem /= *it;
	}

	return SplitPaths{
		.common_ancestor = std::move(common),
		.src_suffix = std::move(src_rem),
		.dst_suffix = std::move(dst_rem),
	};
}

struct Directory {
	fs::path prefix{};
	std::vector<RenameEntry> entries{};
};

struct Tree {
	std::vector<RenameEntry> root{};
	std::vector<Directory> directories{};
};

[[nodiscard]] auto to_directories(Manifest const& manifest) -> Tree {
	auto map = std::flat_map<fs::path, std::vector<RenameEntry>>{};
	for (auto const& in : manifest.entries) {
		auto split_paths = split_common_ancestor(in.source, in.destination);
		auto out = RenameEntry{
			.source = std::move(split_paths.src_suffix),
			.destination = std::move(split_paths.dst_suffix),
		};
		map[split_paths.common_ancestor].push_back(std::move(out));
	}

	auto ret = Tree{};
	for (auto [prefix, entries] : map) {
		if (prefix.empty()) {
			ret.root = std::move(entries);
			continue;
		}

		auto directory = Directory{.prefix = prefix, .entries = std::move(entries)};
		ret.directories.push_back(std::move(directory));
	}

	return ret;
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

	static auto const print_entries = [](std::span<RenameEntry const> entries, int const width) {
		for (auto const& entry : entries) {
			std::println("{: >{}}+ {}", ' ', width, entry.destination.generic_string());
			std::println("{: >{}}- {}", ' ', width, entry.source.generic_string());
		}
	};

	auto const tree = to_directories(manifest);
	print_entries(tree.root, 2);
	for (auto const& directory : tree.directories) {
		std::println("  {}/", directory.prefix.generic_string());
		print_entries(directory.entries, 4);
	}

	for (auto const& path : manifest.orphans) {
		std::println("? {}", path.generic_string());
	}

	if (dry_run) {
		return ExitCode::Success;
	}

	if (!util::prompt_confirmation("rename?")) {
		return to_exit_code(Error::Type::Aborted);
	}

	auto renamer = Renamer{};
	auto const report = renamer.perform_renames(std::move(manifest));

	return report.exit_code;
}
} // namespace vifo
