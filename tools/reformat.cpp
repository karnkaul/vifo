import vifo.agent;
import vifo.build_version;

import clap;

namespace vifo::reformat {
namespace {
[[nodiscard]] auto handle_error(Error const& error) {
	std::println(std::cerr, "{}", error.message);
	return to_exit_code(error.type);
}

[[nodiscard]] auto run(int const argc, char const* const* argv) -> ExitCode {
	auto pattern = std::string_view{};
	auto path = std::string_view{};
	auto recurse = bool{};
	auto dry_run = bool{};
	auto nofile = bool{};
	auto spec = clap::spec::Parameters{
		.parameters =
			{
				clap::named_flag(recurse, "r,recurse"),
				clap::named_flag(dry_run, "d,dry-run"),
				clap::named_flag(nofile, "nofile", "Skip regular files"),
				clap::positional_required(pattern, "PATTERN", "New format pattern (template)"),
				clap::positional_required(path, "PATH", "Path to reformat / recurse"),
			},
		.program =
			{
				.version = build_version_str,
			},
	};
	auto const parse_result = clap::parse_main(std::move(spec), argc, argv);
	if (parse_result.should_early_exit()) {
		return static_cast<ExitCode>(parse_result.return_code());
	}

	auto agent = ReformatAgent::create(pattern);
	if (!agent) {
		return handle_error(agent.error());
	}

	agent->flags = ReformatFlag::Directory;
	if (!nofile) {
		agent->flags |= ReformatFlag::File;
	}
	if (recurse) {
		agent->flags |= ReformatFlag::Recurse;
	}
	agent->dry_run = dry_run;

	return agent->reformat_path(path);
}
} // namespace
} // namespace vifo::reformat

int main(int argc, char** argv) {
	try {
		return static_cast<int>(vifo::reformat::run(argc, argv));
	} catch (std::exception const& e) {
		std::println(std::cerr, "PANIC: {}", e.what());
		return 1;
	} catch (...) {
		std::println(std::cerr, "PANIC!");
		return 1;
	}
}
