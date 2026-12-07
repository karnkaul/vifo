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
	auto source_paths = std::vector<std::string_view>{};
	auto target_directory = std::string_view{};
	auto config_path = std::string_view{};
	auto imdb_id = std::string_view{};
	auto dry_run = bool{};
	auto identify = bool{};
	auto noconfirm = bool{};
	auto spec = clap::spec::Parameters{
		.parameters =
			{
				clap::named_option(config_path, "c,config"),
				clap::named_flag(dry_run, "d,dry-run"),
				clap::named_flag(noconfirm, "noconfirm"),
				clap::named_option(target_directory, "t,target-dir", "Target directory"),
				clap::named_option(imdb_id, "i,imdb-id", "IMDB ID override"),
				clap::named_flag(identify, "i,identify", "Identify Title"),
				clap::positional_list(source_paths, "PATH", "Source path(s)"),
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

	if (source_paths.empty()) {
		std::println(std::cerr, "vifo: at least one source PATH is required");
		return to_exit_code(Error::Type::Argument);
	}

	auto agent = FormatAgent::create(config_path);
	if (!agent) {
		return handle_error(agent.error());
	}

	agent->target_directory = target_directory;
	agent->dry_run = dry_run;
	agent->noconfirm = noconfirm;

	if (identify) {
		return agent->identify_source(source_paths.front(), imdb_id);
	}

	auto agent_paths = std::vector<fs::path>{};
	agent_paths.reserve(source_paths.size());
	for (auto const source_path : source_paths) {
		agent_paths.emplace_back(source_path);
	}

	return agent->format_sources(agent_paths, imdb_id);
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
