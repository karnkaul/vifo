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
	auto source_path = std::string_view{};
	auto target_directory = std::string_view{};
	auto config_path = std::string_view{};
	auto dry_run = bool{};
	auto spec = clap::spec::Parameters{
		.parameters =
			{
				clap::named_option(config_path, "c,config"),
				clap::named_flag(dry_run, "d,dry-run"),
				clap::named_option(target_directory, "t,target-dir", "Target directory"),
				clap::positional_required(source_path, "PATH", "MediaInfo source text"),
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

	auto const rename_info = Agent::RenameInfo{
		.source_path = source_path,
		.target_directory = target_directory,
		.dry_run = dry_run,
	};

	return agent->execute_rename(rename_info);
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
