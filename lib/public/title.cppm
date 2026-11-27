export module vifo.title;

export import vifo.types;
export import klib.core;

export namespace vifo {
namespace fs = std::filesystem;

struct TitleInfo {
	[[nodiscard]] static auto from_filename(fs::path const& path) -> TitleInfo;

	[[nodiscard]] auto is_episode() const -> bool { return episode_index.has_value(); }

	[[nodiscard]] auto to_table() const -> std::string;

	std::string title{};
	std::string title_1{}; // TODO: rename
	std::optional<EpisodeIndex> episode_index{};
	int year{};
};
} // namespace vifo
