module vifo.renamer;

namespace vifo {
auto Renamer::perform_rename(fs::path const& source, fs::path const& destination) const -> ExitCode {
	if (fs::exists(destination)) {
		return handle_error(Error::Type::TargetExists, destination);
	}

	auto const parent = destination.parent_path();
	auto err = std::error_code{};
	if (!parent.empty() && !fs::exists(parent) && !fs::create_directories(parent, err)) {
		return handle_error(Error::Type::DirectoryCreation, parent);
	}

	fs::rename(source, destination, err);
	if (err != std::error_code{}) {
		return handle_error(Error::Type::Rename, destination);
	}

	m_log.info("[ OK ] {}", destination.generic_string());
	return ExitCode::Success;
}

auto Renamer::perform_renames(Manifest const& manifest) const -> Report {
	auto ret = Report{.exit_code = ExitCode::Success};
	for (auto const& entry : manifest.entries) {
		if (entry.source == entry.destination) {
			ret.success.push_back(entry);
			continue;
		}

		auto const source = manifest.root_directory / entry.source;
		auto const destination = manifest.root_directory / entry.destination;
		auto const result = perform_rename(source, destination);
		if (result == ExitCode::Success) {
			ret.success.push_back(entry);
		} else {
			ret.failure.push_back(entry);
		}

		ret.exit_code = prioritize(ret.exit_code, result);
	}
	return ret;
}

auto Renamer::handle_error(Error::Type const type, fs::path const& path) const -> ExitCode {
	m_log.error("[ {} ] {}", Error::type_name_map.to_name(type), path.generic_string());
	return to_exit_code(type);
}
} // namespace vifo
