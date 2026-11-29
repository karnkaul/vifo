export module vifo.title_info;

export import vifo.types;

export namespace vifo {
struct TitleInfo {
	[[nodiscard]] static auto from_filename(fs::path const& path) -> TitleInfo;

	[[nodiscard]] auto is_episode() const -> bool { return episode_index.has_value(); }

	[[nodiscard]] auto to_table() const -> std::string;

	std::string title{};
	std::string episode_title{};
	std::optional<EpisodeIndex> episode_index{};
	std::optional<int> year{};
};
} // namespace vifo
