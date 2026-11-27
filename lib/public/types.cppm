export module vifo.types;

export import klib.core;

export namespace vifo {
namespace fs = std::filesystem;

struct Error {
	enum class Type : std::int8_t {
		Argument = 101,
		Regex,
		Syntax,
		Format,
		Identify,
		Http,
		IO,
		Duplicate,
		Transform,
	};

	inline static auto const type_name_map = klib::EnumNameMap<Type>{
		{Type::Argument, "InvalidArgument"},
		{Type::Regex, "RegexError"},
		{Type::Syntax, "SyntaxError"},
		{Type::Format, "FormatError"},
		{Type::Identify, "IdentifyError"},
		{Type::Http, "HttpError"},
		{Type::IO, "IOError"},
		{Type::Duplicate, "DuplicateError"},
		{Type::Transform, "TransformError"},
	};

	Type type{};
	std::string message{};
};

enum struct ExitCode : std::int8_t { Success = 0 };
[[nodiscard]] constexpr auto to_exit_code(Error::Type const type) { return static_cast<ExitCode>(type); }

enum class Operation : std::int8_t { Rename, Copy, Delete };
auto const operation_name_map = klib::EnumNameMap<Operation>{
	{Operation::Rename, "Rename"},
	{Operation::Copy, "Copy"},
	{Operation::Delete, "Delete"},
};

enum class Outcome : std::int8_t { Success, Failure, Pass };
auto const outcome_name_map = klib::EnumNameMap<Outcome>{
	{Outcome::Success, "Success"},
	{Outcome::Failure, "Failure"},
	{Outcome::Pass, "Pass"},
};

enum class SubtitleFlag : std::uint8_t {
	None = 0,
	English = 1 << 0,
};
[[nodiscard]] constexpr auto enable_enum_bitops(SubtitleFlag /*unused*/) { return true; }

struct SeasonIndex {
	auto operator==(SeasonIndex const&) const -> bool = default;

	int season{};
};

struct EpisodeIndex {
	auto operator==(EpisodeIndex const&) const -> bool = default;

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

struct Manifest {
	struct Entry {
		fs::path source{};
		fs::path destination{};
	};

	fs::path root_directory{};
	std::vector<Entry> entries{};
	std::vector<fs::path> orphans{};
};

struct TitleInfo {
	[[nodiscard]] static auto from_filename(fs::path const& path) -> TitleInfo;

	[[nodiscard]] auto is_episode() const -> bool { return episode_index.has_value(); }

	[[nodiscard]] auto to_table() const -> std::string;

	std::string title{};
	std::string episode_title{};
	std::optional<EpisodeIndex> episode_index{};
	int year{};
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
