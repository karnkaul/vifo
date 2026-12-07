export module vifo.formatter;

export import vifo.video;
export import vifo.title_database;
export import vifo.expression;

export namespace vifo {
class Formatter {
  public:
	static constexpr std::string_view subtitles_directory_v{"subs"};

	[[nodiscard]] static auto create(std::shared_ptr<TitleDatabase> title_database, Templates const& templates)
		-> Result<Formatter>;

	[[nodiscard]] auto format_directories(std::span<VideoDirectory const> directories,
										  fs::path const& destination_root = {}) -> Manifest;

	[[nodiscard]] auto format_directory(VideoDirectory const& directory, fs::path const& destination_root = {})
		-> Manifest {
		return format_directories({&directory, 1}, destination_root);
	}

	std::string_view subtitles_directory{subtitles_directory_v};
	std::string_view imdb_id_override{};

  private:
	enum class VideoType : std::int8_t { Movie, Episode };

	[[nodiscard]] auto get_omdb_title(VideoFile const& source, bool add_orphaned = true) -> std::optional<TitleInfo>;

	[[nodiscard]] auto interpolate_video(bool has_episode_title) const -> std::string;
	void set_destination_prefix();

	void format_video(VideoFile const& video_file);

	void push_entry(fs::path const& source, fs::path const& destination_suffix);
	void push_subtitles(fs::path const& video_destination, std::span<VideoFile::Subtitle const> subtitles);
	void push_video(VideoFile const& source, std::string_view interpolated);

	void push_orphan(fs::path path);

	std::shared_ptr<TitleDatabase> m_title_database;
	Interpolator m_interpolator;

	Environment m_environment{};

	fs::path m_source_root{};
	fs::path m_destination_root{};
	fs::path m_destination_prefix{};
	Manifest m_manifest{};

	VideoType m_video_type{};
};

class Reformatter {
  public:
	[[nodiscard]] static auto create(std::string_view pattern) -> Result<Reformatter>;

	[[nodiscard]] auto reformat_path(fs::path const& path) -> Manifest;

	ReformatFlag flags{ReformatFlag::All};

  private:
	void reformat_entry(fs::path const& path);
	void reformat_directory(fs::path const& path);
	void reformat_file(fs::path const& path);
	void process_path(fs::path const& path);

	Expression m_expression;
	Environment m_environment{};

	Manifest m_manifest{};
};
} // namespace vifo
