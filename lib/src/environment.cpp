module vifo.environment;

namespace vifo {
namespace {}

auto Expression::create(std::string_view text) -> Result<Expression> {
	auto ret = Expression{};
	auto error_message = std::string{};
	auto const per_token = [&](klib::lerp_expr::Token const& token) {
		if (!error_message.empty()) {
			return;
		}

		switch (token.type) {
		case klib::lerp_expr::Token::Type::String: ret.m_atoms.emplace_back(std::string{token.lexeme}); break;
		case klib::lerp_expr::Token::Type::Identifier: {
			auto const identifier = identifier_name_map.to_enum(token.lexeme);
			if (!identifier) {
				error_message = std::format("Unrecognized identifier: '{}'", token.lexeme);
				klib::lerp_expr::Token::Highlight{}.format_to(error_message, token, text);
				return;
			}

			ret.m_atoms.emplace_back(*identifier);
			break;
		}
		}
	};

	klib::lerp_expr::tokenize(text, per_token);
	if (!error_message.empty()) {
		return to_error(Error::Type::Syntax, error_message);
	}

	return ret;
}

auto Environment::get_value(Identifier const identifier) const -> std::string_view {
	auto const it = m_values.find(identifier);
	if (it == m_values.end()) {
		return {};
	}
	return it->second;
}

void Environment::set_value(Identifier const identifier, std::string value) {
	m_values.insert_or_assign(identifier, std::move(value));
}

auto Environment::interpolate(Expression const& expression) const -> std::string {
	auto ret = std::string{};
	auto const visitor = klib::Visitor{
		[&](Identifier const identifier) {
			ret.append(get_value(identifier));
		},
		[&](std::string_view const text) {
			ret.append(text);
		},
	};
	for (auto const& atom : expression.get_atoms()) {
		std::visit(visitor, atom);
	}
	return ret;
}
} // namespace vifo
