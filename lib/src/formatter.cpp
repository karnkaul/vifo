module vifo.formatter;

import vifo.util;

namespace vifo {
namespace {
[[nodiscard]] auto to_filename(fs::path const& source, std::string_view const stem) -> std::string {
	if (stem.empty()) {
		return {};
	}

	auto ret = std::string{stem};
	ret += source.extension().string();
	return ret;
}

void fixup_episode_title(TitleInfo& omdb, TitleInfo const& inferred) {
	static constexpr std::string_view generic_v{"Episode #"};
	if (inferred.episode_title.empty() || inferred.episode_title.starts_with(generic_v)) {
		return;
	}
	if (!omdb.episode_title.empty() && !omdb.episode_title.starts_with(generic_v)) {
		return;
	}
	omdb.episode_title = inferred.episode_title;
}
} // namespace

auto Formatter::create(std::shared_ptr<TitleDatabase> title_database, Templates const& templates) -> Result<Formatter> {
	if (!title_database) {
		return to_error(Error::Type::Argument, "Passed TitleCache is null");
	}

	auto ret = Formatter{};
	ret.m_title_database = std::move(title_database);
	return Interpolator::create(templates).transform([&](Interpolator interpolator) {
		ret.m_interpolator = std::move(interpolator);
		return std::move(ret);
	});
}

auto Formatter::format_directories(std::span<VideoDirectory const> directories, fs::path const& destination_root)
	-> Manifest {
	m_manifest.entries.clear();
	m_manifest.orphans.clear();

	if (destination_root.empty()) {
		m_destination_root = fs::current_path();
	} else {
		m_destination_root = fs::weakly_canonical(destination_root);
	}

	for (auto const& directory : directories) {
		m_source_root = directory.path.parent_path();

		for (auto const& video_file : directory.files) {
			format_video(video_file);
		}
	}

	return std::move(m_manifest);
}

auto Formatter::get_omdb_title(VideoFile const& source, bool const add_orphaned) -> std::optional<TitleInfo> {
	if (source.path.empty()) {
		return {};
	}

	auto omdb_title = m_title_database->get_omdb_title(source.title, imdb_id_override);
	if (!omdb_title && add_orphaned) {
		push_orphan(source.path);
	}

	return omdb_title;
}

auto Formatter::interpolate_video(bool const has_episode_title) const -> std::string {
	if (m_video_type == VideoType::Movie) {
		return m_interpolator.interpolate_movie_video(m_environment);
	}

	if (has_episode_title) {
		return m_interpolator.interpolate_titled_episode(m_environment);
	}

	return m_interpolator.interpolate_untitled_episode(m_environment);
}

void Formatter::set_destination_prefix() {
	if (m_video_type == VideoType::Movie) {
		m_destination_prefix = util::sanitize_for_path(m_interpolator.interpolate_movie_directory(m_environment));
		return;
	}

	m_destination_prefix = util::sanitize_for_path(m_interpolator.interpolate_series_directory(m_environment));

	auto const season_filename = util::sanitize_for_path(m_interpolator.interpolate_season_directory(m_environment));
	m_destination_prefix /= season_filename;
}

void Formatter::format_video(VideoFile const& video_file) {
	if (video_file.title.is_episode()) {
		m_video_type = VideoType::Episode;
	} else {
		m_video_type = VideoType::Movie;
	}

	auto omdb_title = get_omdb_title(video_file);
	if (!omdb_title) {
		return;
	}

	fixup_episode_title(*omdb_title, video_file.title);
	auto const has_episode_title = !omdb_title->episode_title.empty();
	m_environment.set_title(std::move(*omdb_title));

	auto const interpolated = interpolate_video(has_episode_title);
	set_destination_prefix();
	push_video(video_file, interpolated);
}

void Formatter::push_entry(fs::path const& source, fs::path const& destination_suffix) {
	auto entry = RenameEntry{
		.source = fs::canonical(source),
		.destination = fs::weakly_canonical(m_destination_root / m_destination_prefix / destination_suffix),
	};

	if (entry.source == entry.destination) {
		return;
	}

	m_manifest.entries.push_back(std::move(entry));
}

void Formatter::push_subtitles(fs::path const& video_destination, std::span<VideoFile::Subtitle const> subtitles) {
	auto subtitle_number = 0;
	auto const common_stem = video_destination.stem().string();
	for (auto const& subtitle : subtitles) {
		++subtitle_number;

		auto stem = common_stem;
		if ((subtitle.flags & SubtitleFlag::English) == SubtitleFlag::English) {
			stem += ".en";
		}
		std::format_to(std::back_inserter(stem), ".sub_{:02}", subtitle_number);

		auto filename = fs::path{to_filename(subtitle.path, stem)};

		if (!subtitles_directory.empty()) {
			filename = subtitles_directory / filename;
		}

		push_entry(subtitle.path, filename);
	}
}

void Formatter::push_video(VideoFile const& source, std::string_view const interpolated) {
	auto const sanitized = util::sanitize_for_path(interpolated);
	auto const video_destination = fs::path{to_filename(source.path, sanitized)};
	if (video_destination.empty()) {
		push_orphan(source.path);
		return;
	}

	push_entry(source.path, video_destination);
	push_subtitles(video_destination, source.subtitles);
}

void Formatter::push_orphan(fs::path path) { m_manifest.orphans.push_back(std::move(path)); }

auto Reformatter::create(std::string_view const pattern) -> Result<Reformatter> {
	auto ret = Reformatter{};
	return Expression::create(pattern).transform([&](Expression expression) {
		ret.m_expression = std::move(expression);
		return std::move(ret);
	});
}

auto Reformatter::reformat_path(fs::path const& path) -> Manifest {
	m_manifest.entries.clear();
	m_manifest.orphans.clear();

	process_path(path);

	return std::move(m_manifest);
}

void Reformatter::reformat_entry(fs::path const& path) {
	if (fs::is_symlink(path)) {
		return;
	}

	auto source = fs::weakly_canonical(path);
	auto title_info = util::parse_title_info(source);
	if (title_info.title.empty()) {
		return;
	}

	m_environment.set_title(std::move(title_info));
	auto const filename = to_filename(source, m_environment.interpolate(m_expression));
	if (filename.empty()) {
		m_manifest.orphans.push_back(std::move(source));
		return;
	}

	auto const parent = source.parent_path();
	auto entry = RenameEntry{.source = std::move(source), .destination = parent / filename};
	m_manifest.entries.push_back(std::move(entry));
}

void Reformatter::reformat_directory(fs::path const& path) {
	if ((flags & ReformatFlag::Directory) != ReformatFlag::Directory) {
		return;
	}

	reformat_entry(path);
}

void Reformatter::reformat_file(fs::path const& path) {
	if ((flags & ReformatFlag::File) != ReformatFlag::File) {
		return;
	}

	reformat_entry(path);
}

void Reformatter::process_path(fs::path const& path) {
	if (fs::is_regular_file(path)) {
		reformat_file(path);
		return;
	}

	if ((flags & ReformatFlag::Recurse) != ReformatFlag::Recurse) {
		reformat_directory(path);
		return;
	}

	auto err = std::error_code{};
	for (auto const& it : fs::directory_iterator{path, err}) {
		if (it.is_directory()) {
			reformat_directory(it.path());
		} else {
			reformat_file(it.path());
		}
	}
}
} // namespace vifo
