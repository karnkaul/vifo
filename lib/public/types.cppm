export module vifo.types;

export import klib.core;

export namespace vifo {
namespace fs = std::filesystem;

struct Error {
	// TODO: cleanup
	// Regex
	enum class Type : std::int8_t {
		Argument = 101,
		Regex,
		Syntax,
		Identify,
		DuplicateDestination,
		TargetExists,
		DirectoryCreation,
		Rename,
		Aborted,
	};

	inline static auto const type_name_map = klib::EnumNameMap<Type>{
		{Type::Argument, "InvalidArgument"},
		{Type::Regex, "RegexError"},
		{Type::Syntax, "SyntaxError"},
		{Type::Identify, "IdentifyError"},
		{Type::DuplicateDestination, "DuplicateDestination"},
		{Type::TargetExists, "TargetExists"},
		{Type::DirectoryCreation, "DirectoryCreationFailure"},
		{Type::Rename, "RenameFailure"},
		{Type::Aborted, "Aborted"},
	};

	Type type{};
	std::string message{};
};

enum struct ExitCode : std::int8_t { Success = 0 };
[[nodiscard]] constexpr auto to_exit_code(Error::Type const type) { return static_cast<ExitCode>(type); }
[[nodiscard]] constexpr auto prioritize(ExitCode const current, ExitCode const next) {
	if (current != ExitCode::Success) {
		return current;
	}
	return next;
}

enum class SubtitleFlag : std::uint8_t {
	None = 0,
	English = 1 << 0,
};
[[nodiscard]] constexpr auto enable_enum_bitops(SubtitleFlag /*unused*/) { return true; }

enum class EntryFlag : std::uint8_t {
	None = 0,
	Duplicate = 1 << 0,
	Exists = 1 << 1,
};
[[nodiscard]] constexpr auto enable_enum_bitops(EntryFlag /*unused*/) { return true; }

enum class ReformatFlag : std::uint8_t {
	None = 0,
	File = 1 << 0,
	Directory = 1 << 1,
	Recurse = 1 << 2,
	All = File | Directory | Recurse,
};
[[nodiscard]] constexpr auto enable_enum_bitops(ReformatFlag /*unused*/) { return true; }

struct SeasonIndex {
	auto operator<=>(SeasonIndex const&) const = default;

	int season{};
};

struct EpisodeIndex {
	[[nodiscard]] constexpr auto to_season_index() const -> SeasonIndex { return SeasonIndex{.season = season}; }

	auto operator<=>(EpisodeIndex const&) const = default;

	int season{};
	int episode{};
};

template <typename Type>
using Result = std::expected<Type, Error>;
[[nodiscard]] auto to_error(Error::Type const type, std::string_view const msg) -> std::unexpected<Error> {
	auto formatted_msg = std::format("{}: {}", Error::type_name_map.to_name(type), msg);
	return std::unexpected{Error{.type = type, .message = std::move(formatted_msg)}};
}

struct MovieTemplate {
	std::string_view video{};
	std::string_view directory{};
};

struct SeriesTemplate {
	std::string_view titled_video{};
	std::string_view untitled_video{};
	std::string_view season_directory{};
	std::string_view series_directory{};
};

struct Templates {
	MovieTemplate movie{};
	SeriesTemplate series{};
};

struct TitleInfo {
	[[nodiscard]] auto is_episode() const -> bool { return episode_index.has_value(); }

	std::string title{};
	std::string imdb_id{};
	std::string episode_title{};
	std::optional<EpisodeIndex> episode_index{};
	std::optional<int> year{};
};

struct RenameEntry {
	fs::path source{};
	fs::path destination{};
	EntryFlag flags{};
};

struct Manifest {
	std::vector<RenameEntry> entries{};
	std::vector<fs::path> orphans{};
};

struct Report {
	ExitCode exit_code{};
	std::vector<RenameEntry> success{};
	std::vector<RenameEntry> failure{};
};

struct EntryList {
	struct Directory {
		fs::path prefix{};
		std::vector<RenameEntry> entries{};
	};

	std::vector<Directory> directories{};
};
} // namespace vifo

template <>
struct std::formatter<vifo::EpisodeIndex> : klib::FormatParser {
	static auto format(vifo::EpisodeIndex const index, format_context& fc) -> format_context::iterator {
		return format_to(fc.out(), "S{:02}E{:02}", index.season, index.episode);
	}
};

template <>
struct std::formatter<vifo::SeasonIndex> : klib::FormatParser {
	static auto format(vifo::SeasonIndex const index, format_context& fc) -> format_context::iterator {
		return format_to(fc.out(), "S{:02}", index.season);
	}
};
