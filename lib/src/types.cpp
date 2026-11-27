module vifo.types;

namespace vifo {
namespace {
[[nodiscard]] auto format_message(Error::Type const type, std::string_view const msg) {
	return std::format("{}: {}", Error::type_name_map.to_name(type), msg);
}
} // namespace
} // namespace vifo

auto vifo::to_error(Error::Type const type, std::string_view const msg) -> std::unexpected<Error> {
	return std::unexpected{Error{.type = type, .message = format_message(type, msg)}};
}
