/* ********************************************************************************** */
/*                                                                                    */
/*                                                      :::::::::: :::::::::   :::::: */
/*   nullopt.cpp                                       :+:        :+:    :+: :+:    : */
/*                                                    +:+        +:+    +:+ +:+       */
/*   By: flaviobc <github.com/GitFlaviobc>           :#::+::#   +#++:++#+  +#+        */
/*                                                  +#+        +#+    +#+ +#+         */
/*   Created: 2026/06/12 17:28:59 by flaviobc      #+#        #+#    #+# #+#    #+#   */
/*   Updated: 2026/06/12 17:29:03 by flaviobc     ###        #########   ########     */
/*                                                                                    */
/* ********************************************************************************** */

#include <iostream>
#include <optional>
#include <string>
#include <vector>
#include <functional>
#include <regex>
#include <iomanip>
#include <sstream>

// ══════════════════════════════════════════════════════════════════════════════
//  PARTE 1 — Distinção entre três estados de um campo
//
//  std::nullopt não é "string vazia" nem "não foi tocado".
//  É o estado controlado de ausência explícita.
//
//  Três estados possíveis para um campo opcional:
//    std::nullopt        → campo não preenchido (ausente)
//    std::optional{""}   → campo preenchido com string vazia (inválido)
//    std::optional{"abc"}→ campo preenchido com valor
// ══════════════════════════════════════════════════════════════════════════════

// ── Resultado de uma validação individual ────────────────────────────────────
struct ResultadoCampo {
	std::string campo;
	bool        valido;
	std::string mensagem;   // vazia se valido == true
};

// ── Formulário de cadastro ────────────────────────────────────────────────────
// Campos obrigatórios: string (sempre têm valor — podem ser inválidos)
// Campos opcionais:    optional<string> — nullopt = não preenchido = ok
struct FormularioCadastro {
	// Obrigatórios
	std::string             nome;
	std::string             email;
	std::string             senha;

	// Opcionais — nullopt é o estado padrão correto
	std::optional<std::string> telefone     = std::nullopt;
	std::optional<std::string> cpf          = std::nullopt;
	std::optional<std::string> data_nasc    = std::nullopt;
	std::optional<std::string> site_pessoal = std::nullopt;
	std::optional<std::string> bio          = std::nullopt;

	void imprimir() const {
		auto campo = [](const std::string& label, const std::string& val) {
			std::cout << "  " << std::left << std::setw(16) << label
					<< ": " << (val.empty() ? "(vazio)" : val) << "\n";
		};
		auto opt_campo = [](const std::string& label,
							const std::optional<std::string>& opt) {
			std::cout << "  " << std::left << std::setw(16) << label << ": ";
			if (!opt.has_value())       std::cout << "[nullopt — não preenchido]\n";
			else if (opt->empty())      std::cout << "[string vazia — inválido]\n";
			else                        std::cout << *opt << "\n";
		};

		std::cout << "  ┌─ Formulário ────────────────────────────────\n";
		campo("nome",       nome);
		campo("email",      email);
		campo("senha",      std::string(senha.size(), '*'));
		opt_campo("telefone",     telefone);
		opt_campo("cpf",          cpf);
		opt_campo("data_nasc",    data_nasc);
		opt_campo("site_pessoal", site_pessoal);
		opt_campo("bio",          bio);
		std::cout << "  └────────────────────────────────────────────\n\n";
	}
};

// ══════════════════════════════════════════════════════════════════════════════
//  PARTE 2 — Regras de validação
// ══════════════════════════════════════════════════════════════════════════════

// Verifica se string tem pelo menos N chars não-espaço
bool tem_conteudo(const std::string& s, std::size_t min = 1) {
	std::size_t n = 0;
	for (char c : s) if (!std::isspace(c)) ++n;
	return n >= min;
}

bool email_valido(const std::string& s) {
	// Regex simples: algo@algo.algo
	static const std::regex re{R"([^@\s]+@[^@\s]+\.[^@\s]+)"};
	return std::regex_match(s, re);
}

bool senha_forte(const std::string& s) {
	if (s.size() < 8) return false;
	bool tem_upper = false, tem_digit = false;
	for (char c : s) {
		if (std::isupper(c)) tem_upper = true;
		if (std::isdigit(c)) tem_digit = true;
	}
	return tem_upper && tem_digit;
}

bool cpf_formato(const std::string& s) {
	// Aceita "000.000.000-00" ou 11 dígitos
	static const std::regex re{R"(\d{3}\.?\d{3}\.?\d{3}-?\d{2})"};
	return std::regex_match(s, re);
}

bool telefone_formato(const std::string& s) {
	static const std::regex re{R"([\d\s()\-+]{8,15})"};
	return std::regex_match(s, re);
}

bool url_formato(const std::string& s) {
	static const std::regex re{R"(https?://[^\s]+)"};
	return std::regex_match(s, re);
}

bool data_formato(const std::string& s) {
	// dd/mm/aaaa
	static const std::regex re{R"(\d{2}/\d{2}/\d{4})"};
	return std::regex_match(s, re);
}

// ══════════════════════════════════════════════════════════════════════════════
//  PARTE 3 — Validador
// ══════════════════════════════════════════════════════════════════════════════

class ValidadorCadastro {
public:
	struct RelatorioValidacao {
		bool                        aprovado;
		std::vector<ResultadoCampo> erros;
		std::vector<std::string>    avisos;    // campos opcionais com dado mas inválido

		void imprimir() const {
			std::cout << "  Status: " << (aprovado ? "✓ APROVADO" : "✗ REPROVADO") << "\n\n";

			if (!erros.empty()) {
				std::cout << "  Erros obrigatórios:\n";
				for (auto& e : erros)
					std::cout << "    ✗ " << std::left << std::setw(16)
							<< e.campo << " — " << e.mensagem << "\n";
				std::cout << "\n";
			}
			if (!avisos.empty()) {
				std::cout << "  Avisos (campos opcionais inválidos):\n";
				for (auto& a : avisos)
					std::cout << "    ⚠  " << a << "\n";
				std::cout << "\n";
			}
			if (erros.empty() && avisos.empty())
				std::cout << "  Todos os campos estão corretos.\n\n";
		}
	};

	RelatorioValidacao validar(const FormularioCadastro& f) const {
		RelatorioValidacao rel;
		rel.aprovado = true;

		// ── Campos obrigatórios ────────────────────────────────────────────
		auto checar = [&](const std::string& campo,
						const std::string& valor,
						std::function<bool(const std::string&)> regra,
						const std::string& msg) {
			if (!regra(valor)) {
				rel.erros.push_back({campo, false, msg});
				rel.aprovado = false;
			}
		};

		checar("nome",  f.nome,  [](auto& s){ return tem_conteudo(s, 3); },
			"mínimo 3 caracteres");
		checar("email", f.email, email_valido,
			"formato inválido (ex: usuario@dominio.com)");
		checar("senha", f.senha, senha_forte,
			"mínimo 8 chars, 1 maiúscula e 1 número");

		// ── Campos opcionais — o núcleo do projeto ─────────────────────────
		//
		// A regra é simples:
		//   nullopt  → campo ausente → NÃO valida → NÃO é erro
		//   has_value() → campo presente → DEVE ser válido → pode ser aviso
		//
		// std::nullopt é o estado "não me preocupo com isso agora" — controlado.

		auto checar_opcional = [&](const std::string& campo,
								const std::optional<std::string>& opt,
								std::function<bool(const std::string&)> regra,
								const std::string& msg) {
			if (!opt.has_value()) return;              // nullopt → ignora silenciosamente

			// O usuário preencheu: agora sim validamos
			if (opt->empty() || !regra(*opt)) {
				rel.avisos.push_back(campo + ": " + msg);
				// Opcional inválido vira aviso, não erro fatal — não bloqueia
			}
		};

		checar_opcional("telefone",     f.telefone,     telefone_formato,
						"formato esperado: (11) 91234-5678");
		checar_opcional("cpf",          f.cpf,          cpf_formato,
						"formato esperado: 000.000.000-00");
		checar_opcional("data_nasc",    f.data_nasc,    data_formato,
						"formato esperado: dd/mm/aaaa");
		checar_opcional("site_pessoal", f.site_pessoal, url_formato,
						"deve começar com http:// ou https://");
		checar_opcional("bio",          f.bio,
						[](const std::string& s){ return tem_conteudo(s, 10); },
						"bio muito curta (mínimo 10 caracteres)");

		return rel;
	}
};

// ══════════════════════════════════════════════════════════════════════════════
//  DEMO 1 — três estados: nullopt vs vazio vs preenchido
// ══════════════════════════════════════════════════════════════════════════════
void demo_tres_estados() {
	std::cout << "══════════════════════════════════════════════════════\n";
	std::cout << " DEMO 1 — Os três estados de um campo opcional\n";
	std::cout << "══════════════════════════════════════════════════════\n\n";

	std::optional<std::string> estado1 = std::nullopt;   // não preenchido
	std::optional<std::string> estado2 = std::string{""};// preenchido, mas vazio
	std::optional<std::string> estado3 = "João Silva";   // preenchido e válido

	auto descrever = [](const std::string& label,
						const std::optional<std::string>& opt) {
		std::cout << "  " << std::left << std::setw(24) << label;
		std::cout << "has_value=" << std::boolalpha << opt.has_value();
		if (opt) std::cout << "  valor=\"" << *opt << "\"";
		std::cout << "\n";
	};

	descrever("nullopt",               estado1);
	descrever("optional{\"\"}",        estado2);
	descrever("optional{\"João\"}",    estado3);

	std::cout << "\n  Comparações:\n";
	std::cout << "  estado1 == std::nullopt : " << (estado1 == std::nullopt) << "\n";
	std::cout << "  estado2 == std::nullopt : " << (estado2 == std::nullopt) << "\n";
	std::cout << "  estado2->empty()        : " << estado2->empty() << "\n";

	// Atribuir nullopt esvazia um optional com valor
	estado3 = std::nullopt;
	std::cout << "\n  Após estado3 = std::nullopt:\n";
	std::cout << "  estado3.has_value()     : " << estado3.has_value() << "\n";
	std::cout << "  (o objeto T dentro foi destruído)\n\n";
}

// ══════════════════════════════════════════════════════════════════════════════
//  DEMO 2 — cenários de formulário
// ══════════════════════════════════════════════════════════════════════════════
void demo_formularios() {
	ValidadorCadastro validador;

	std::cout << "══════════════════════════════════════════════════════\n";
	std::cout << " DEMO 2 — Cenário A: cadastro mínimo válido\n";
	std::cout << "══════════════════════════════════════════════════════\n\n";
	{
		FormularioCadastro f;
		f.nome  = "Maria Souza";
		f.email = "maria@email.com";
		f.senha = "Senha123";
		// Todos os opcionais permanecem nullopt — isso é correto e esperado
		f.imprimir();
		validador.validar(f).imprimir();
	}

	std::cout << "══════════════════════════════════════════════════════\n";
	std::cout << " DEMO 3 — Cenário B: cadastro completo válido\n";
	std::cout << "══════════════════════════════════════════════════════\n\n";
	{
		FormularioCadastro f;
		f.nome         = "Carlos Ferreira";
		f.email        = "carlos@empresa.com";
		f.senha        = "Senh@456";
		f.telefone     = "11 91234-5678";
		f.cpf          = "123.456.789-09";
		f.data_nasc    = "15/03/1990";
		f.site_pessoal = "https://carlos.dev";
		f.bio          = "Desenvolvedor backend com 10 anos de experiência.";
		f.imprimir();
		validador.validar(f).imprimir();
	}

	std::cout << "══════════════════════════════════════════════════════\n";
	std::cout << " DEMO 4 — Cenário C: obrigatórios inválidos\n";
	std::cout << "══════════════════════════════════════════════════════\n\n";
	{
		FormularioCadastro f;
		f.nome  = "Jo";              // muito curto
		f.email = "nao-e-email";     // sem @
		f.senha = "fraca";           // sem maiúscula nem número
		f.imprimir();
		validador.validar(f).imprimir();
	}

	std::cout << "══════════════════════════════════════════════════════\n";
	std::cout << " DEMO 5 — Cenário D: opcionais preenchidos mas inválidos\n";
	std::cout << "══════════════════════════════════════════════════════\n\n";
	{
		FormularioCadastro f;
		f.nome         = "Pedro Alves";
		f.email        = "pedro@email.com";
		f.senha        = "Valida99";
		f.telefone     = "abc";              // opcional preenchido, formato errado
		f.cpf          = "000";              // opcional preenchido, CPF inválido
		f.site_pessoal = "meusite.com";      // falta https://
		f.bio          = "curta";            // opcional preenchido, muito curta
		// data_nasc permanece nullopt — não gera aviso
		f.imprimir();
		validador.validar(f).imprimir();
	}
}

// ══════════════════════════════════════════════════════════════════════════════
//  DEMO 6 — reset e swap de optionals
// ══════════════════════════════════════════════════════════════════════════════
void demo_reset_swap() {
	std::cout << "══════════════════════════════════════════════════════\n";
	std::cout << " DEMO 6 — reset(), swap() e emplace()\n";
	std::cout << "══════════════════════════════════════════════════════\n\n";

	std::optional<std::string> a = "primeiro valor";
	std::optional<std::string> b = std::nullopt;

	std::cout << "  a = \"" << a.value_or("nullopt") << "\"\n";
	std::cout << "  b = \"" << b.value_or("nullopt") << "\"\n\n";

	a.swap(b);   // troca conteúdo dos dois optionals
	std::cout << "  Após a.swap(b):\n";
	std::cout << "  a = \"" << a.value_or("nullopt") << "\"\n";
	std::cout << "  b = \"" << b.value_or("nullopt") << "\"\n\n";

	b.reset();   // equivalente a b = std::nullopt, mas chama destrutor explicitamente
	std::cout << "  Após b.reset():\n";
	std::cout << "  b.has_value() = " << b.has_value() << "\n\n";

	// emplace() constrói o T no lugar, sem criar objeto temporário
	a.emplace("construído in-place via emplace()");
	std::cout << "  Após a.emplace(\"...\"):\n";
	std::cout << "  a = \"" << *a << "\"\n\n";
}

int main() {
	demo_tres_estados();
	demo_formularios();
	demo_reset_swap();
	return 0;
}