import vifo.agent;
import vifo.build_version;

import clap;

namespace vifo::cli {
namespace {
[[nodiscard]] auto handle_error(Error const& error) {
	std::println(std::cerr, "{}", error.message);
	return to_exit_code(error.type);
}

[[nodiscard]] auto run(int const argc, char const* const* argv) -> ExitCode {
	auto path = std::string_view{};
	auto config_path = std::string_view{};
	auto season_scope = bool{};
	auto dry_run = bool{};
	auto spec = clap::spec::Parameters{
		.parameters =
			{
				clap::named_option(config_path, "c,config"),
				clap::named_flag(season_scope, "s,season"),
				clap::named_flag(dry_run, "d,dry-run"),
				clap::positional_required(path, "PATH", "MediaInfo source text"),
			},
		.program =
			{
				.name = "vifo",
				.version = build_version_str,
			},
	};
	auto const parse_result = clap::parse_main(std::move(spec), argc, argv);
	if (parse_result.should_early_exit()) {
		return static_cast<ExitCode>(parse_result.return_code());
	}

	auto agent = Agent::create(config_path);
	if (!agent) {
		return handle_error(agent.error());
	}

	if (season_scope) {
		agent->set_format_scope(FormatScope::Season);
	}

	return agent->execute(path, dry_run);
}
} // namespace
} // namespace vifo::cli

int main(int argc, char** argv) {
	try {
		return static_cast<int>(vifo::cli::run(argc, argv));
	} catch (std::exception const& e) {
		std::println(std::cerr, "PANIC: {}", e.what());
		return 1;
	} catch (...) {
		std::println(std::cerr, "PANIC!");
		return 1;
	}
}
