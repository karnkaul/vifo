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
} // namespace

Formatter::Formatter(TitleCache& title_cache, Interpolator const& interpolator)
	: m_title_cache(&title_cache),
	  m_interpolator(&interpolator) {}

auto Formatter::format_directory(VideoDirectory const& directory) -> Manifest {
	m_manifest = {};
	m_manifest.destination_root = directory.path.parent_path();
	for (auto const& video_file : directory.files) {
		format_video(video_file);
	}
	return std::move(m_manifest);
}

void Formatter::format_movie(VideoFile const& video_file) {
	if (video_file.path.empty()) {
		return;
	}

	auto omdb_title = m_title_cache->get_omdb_title(video_file.title);
	if (!omdb_title) {
		return;
	}

	m_environment.set_title(std::move(*omdb_title));

	auto const interpolated = m_interpolator->interpolate_movie_video(m_environment);
	m_destination_prefix = util::sanitize_for_path(m_interpolator->interpolate_movie_directory(m_environment));

	push_video(video_file, interpolated);
}

void Formatter::format_episode(VideoFile const& video_file) {
	if (video_file.path.empty()) {
		return;
	}

	auto omdb_title = m_title_cache->get_omdb_title(video_file.title);
	if (!omdb_title) {
		return;
	}

	auto const has_episode_title = !omdb_title->title_1.empty();

	m_environment.set_title(std::move(*omdb_title));

	auto const interpolated = [&] {
		if (has_episode_title) {
			return m_interpolator->interpolate_titled_episode(m_environment);
		}
		return m_interpolator->interpolate_untitled_episode(m_environment);
	}();

	if (scope == Scope::Series) {
		m_destination_prefix = util::sanitize_for_path(m_interpolator->interpolate_series_directory(m_environment));
	} else {
		m_destination_prefix.clear();
	}

	auto const season_filename = util::sanitize_for_path(m_interpolator->interpolate_season_directory(m_environment));
	if (season_filename.empty()) {
		// TODO: warning
	}
	m_destination_prefix /= season_filename;

	push_video(video_file, interpolated);
}

void Formatter::format_video(VideoFile const& video_file) {
	if (video_file.title.is_episode()) {
		format_episode(video_file);
	} else {
		format_movie(video_file);
	}
}

void Formatter::push_entry(fs::path source, fs::path const& destination_suffix) {
	auto entry = Manifest::Entry{
		.source = std::move(source),
		.destination = m_destination_prefix / destination_suffix,
	};

	if (fs::canonical(entry.source) == fs::weakly_canonical(m_manifest.destination_root / entry.destination)) {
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
		// TODO
		return;
	}

	push_entry(source.path, video_destination);
	push_subtitles(video_destination, source.subtitles);
}
} // namespace vifo
