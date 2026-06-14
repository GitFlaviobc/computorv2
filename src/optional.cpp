/* ********************************************************************************** */
/*                                                                                    */
/*                                                      :::::::::: :::::::::   :::::: */
/*   optional.cpp                                      :+:        :+:    :+: :+:    : */
/*                                                    +:+        +:+    +:+ +:+       */
/*   By: flaviobc <github.com/GitFlaviobc>           :#::+::#   +#++:++#+  +#+        */
/*                                                  +#+        +#+    +#+ +#+         */
/*   Created: 2026/06/12 17:28:24 by flaviobc      #+#        #+#    #+# #+#    #+#   */
/*   Updated: 2026/06/12 17:28:36 by flaviobc     ###        #########   ########     */
/*                                                                                    */
/* ********************************************************************************** */

#include <iostream>
#include <optional>
#include <vector>
#include <string>
#include <algorithm>
#include <iomanip>
#include <functional>
#include <sstream>

// ══════════════════════════════════════════════════════════════════════════════
//  PARTE 1 — Estruturas de domínio
// ══════════════════════════════════════════════════════════════════════════════

enum class Perfil { Admin, Editor, Visitante };

std::string str(Perfil p) {
	switch (p) {
		case Perfil::Admin:    return "Admin";
		case Perfil::Editor:   return "Editor";
		case Perfil::Visitante:return "Visitante";
	}
	return "?";
}

struct Endereco {
	std::string rua;
	std::string cidade;
	std::string cep;
};

struct Usuario {
	int         id;
	std::string nome;
	std::string email;
	Perfil      perfil;

	// Campos genuinamente opcionais — nem todo usuário os preenche
	std::optional<Endereco>    endereco;     // pode não ter cadastrado
	std::optional<std::string> telefone;     // campo opcional no cadastro
	std::optional<int>         idade;        // LGPD: usuário pode omitir

	void imprimir() const {
		std::cout << "  ┌─ Usuario #" << id << "\n";
		std::cout << "  │  nome    : " << nome   << "\n";
		std::cout << "  │  email   : " << email  << "\n";
		std::cout << "  │  perfil  : " << str(perfil) << "\n";

		// value_or() — fornece fallback sem if/else
		std::cout << "  │  telefone: " << telefone.value_or("(não informado)") << "\n";
		std::cout << "  │  idade   : "
				<< (idade ? std::to_string(*idade) + " anos" : "(não informado)") << "\n";

		if (endereco) {
			// operator* e operator-> funcionam igual a ponteiro (sem checar null)
			std::cout << "  │  endereço: " << endereco->rua
					<< ", " << endereco->cidade
					<< " - " << endereco->cep << "\n";
		} else {
			std::cout << "  │  endereço: (não cadastrado)\n";
		}
		std::cout << "  └────────────────────────────────────\n";
	}
};

// ══════════════════════════════════════════════════════════════════════════════
//  PARTE 2 — Banco de dados em memória
// ══════════════════════════════════════════════════════════════════════════════

class BancoDados {
	std::vector<Usuario> usuarios_;

public:
	BancoDados() {
		// Popula com dados variados — alguns campos opcionais preenchidos, outros não
		usuarios_ = {
			{ 1, "Ana Lima",    "ana@email.com",    Perfil::Admin,
			Endereco{"Rua das Flores, 10", "São Paulo", "01310-100"},
			"11 91234-5678", 34 },

			{ 2, "Bruno Melo",  "bruno@email.com",  Perfil::Editor,
			std::nullopt,           // sem endereço
			"21 98765-4321", std::nullopt },  // idade não informada

			{ 3, "Carla Dias",  "carla@email.com",  Perfil::Visitante,
			Endereco{"Av. Brasil, 200", "Rio de Janeiro", "20040-020"},
			std::nullopt,           // sem telefone
			28 },

			{ 4, "Diego Ruas",  "diego@email.com",  Perfil::Editor,
			std::nullopt,           // sem endereço
			std::nullopt,           // sem telefone
			std::nullopt },         // sem idade — tudo opcional vazio

			{ 5, "Elena Cruz",  "elena@email.com",  Perfil::Admin,
			Endereco{"Rua XV, 50", "Curitiba", "80010-010"},
			"41 92222-3333", 41 },
		};
	}

	// ── Busca por ID — o retorno mais simples de optional ────────────────────
	// Antes do optional: retornar -1, nullptr, ou lançar exceção.
	// Com optional: o tipo diz explicitamente "pode não existir".
	std::optional<Usuario> buscarPorId(int id) const {
		auto it = std::find_if(usuarios_.begin(), usuarios_.end(),
			[id](const Usuario& u) { return u.id == id; });

		if (it == usuarios_.end())
			return std::nullopt;   // ausência explícita e tipada
		return *it;                // construção implícita do optional<Usuario>
	}

	// ── Busca por email ───────────────────────────────────────────────────────
	std::optional<Usuario> buscarPorEmail(const std::string& email) const {
		auto it = std::find_if(usuarios_.begin(), usuarios_.end(),
			[&email](const Usuario& u) { return u.email == email; });
		return it != usuarios_.end() ? std::optional{*it} : std::nullopt;
	}

	// ── Busca por perfil — retorna o primeiro encontrado ─────────────────────
	std::optional<Usuario> buscarPorPerfil(Perfil p) const {
		auto it = std::find_if(usuarios_.begin(), usuarios_.end(),
			[p](const Usuario& u) { return u.perfil == p; });
		return it != usuarios_.end() ? std::optional{*it} : std::nullopt;
	}

	// ── Busca com predicado genérico ──────────────────────────────────────────
	std::optional<Usuario> buscar(std::function<bool(const Usuario&)> pred) const {
		auto it = std::find_if(usuarios_.begin(), usuarios_.end(), pred);
		return it != usuarios_.end() ? std::optional{*it} : std::nullopt;
	}

	// ── Extrai campo opcional de um usuário encontrado (optional encadeado) ──
	// Retorna optional<T> de um campo de um usuário opcional.
	// Demonstra o padrão "optional chaining" manual em C++17.
	std::optional<std::string> buscarTelefone(int id) const {
		auto usuario = buscarPorId(id);
		if (!usuario) return std::nullopt;      // usuário não existe
		return usuario->telefone;               // repassa o optional<string> interno
	}

	std::optional<Endereco> buscarEndereco(int id) const {
		auto u = buscarPorId(id);
		return u ? u->endereco : std::nullopt;
	}

	const std::vector<Usuario>& todos() const { return usuarios_; }
};

// ══════════════════════════════════════════════════════════════════════════════
//  DEMO 1 — Formas de consumir um optional<Usuario>
// ══════════════════════════════════════════════════════════════════════════════
void demo_consumir(const BancoDados& db) {
	std::cout << "══════════════════════════════════════════════════════\n";
	std::cout << " DEMO 1 — Quatro formas de consumir optional<Usuario>\n";
	std::cout << "══════════════════════════════════════════════════════\n\n";

	// ── Forma 1: if com inicializador (C++17) — o idioma mais limpo ──────────
	// A variável `u` só existe dentro do bloco — escopo controlado.
	std::cout << "  [1] if (auto u = buscarPorId(1)) — inicializador no if:\n";
	if (auto u = db.buscarPorId(1)) {
		u->imprimir();
	} else {
		std::cout << "  Não encontrado.\n\n";
	}

	// ── Forma 2: has_value() + value() ───────────────────────────────────────
	// value() lança std::bad_optional_access se estiver vazio.
	std::cout << "  [2] has_value() + value():\n";
	auto r2 = db.buscarPorId(99);
	if (r2.has_value()) {
		std::cout << "  Encontrado: " << r2.value().nome << "\n\n";
	} else {
		std::cout << "  ID 99 não existe — r2.has_value() = false\n\n";
	}

	// ── Forma 3: value_or() — fallback sem if/else ────────────────────────────
	// Ideal quando você precisa de um valor padrão para exibição ou lógica.
	std::cout << "  [3] value_or() com Usuario sentinela:\n";
	Usuario ausente{ 0, "Usuário Desconhecido", "", Perfil::Visitante,
					std::nullopt, std::nullopt, std::nullopt };

	auto u3 = db.buscarPorId(42).value_or(ausente);
	std::cout << "  buscarPorId(42).value_or(ausente) → nome = \""
			<< u3.nome << "\"\n\n";

	// ── Forma 4: operator bool + operator* ────────────────────────────────────
	// Mais próximo do estilo de ponteiro — familiar mas menos seguro que value().
	std::cout << "  [4] operator bool + operator* (estilo ponteiro):\n";
	auto u4 = db.buscarPorEmail("carla@email.com");
	if (u4) {                          // operator bool
		std::cout << "  Encontrado via email: " << (*u4).nome
				<< "  (perfil=" << str((*u4).perfil) << ")\n\n";
	}
}

// ══════════════════════════════════════════════════════════════════════════════
//  DEMO 2 — optional em campos aninhados (optional chaining)
// ══════════════════════════════════════════════════════════════════════════════
void demo_aninhado(const BancoDados& db) {
	std::cout << "══════════════════════════════════════════════════════\n";
	std::cout << " DEMO 2 — optional aninhado: campos opcionais dentro\n";
	std::cout << "          de um Usuario que já é optional\n";
	std::cout << "══════════════════════════════════════════════════════\n\n";

	std::vector<int> ids = {1, 2, 3, 4, 99};

	std::cout << "  " << std::left
			<< std::setw(5)  << "ID"
			<< std::setw(18) << "Telefone"
			<< std::setw(32) << "Cidade"
			<< "\n";
	std::cout << "  " << std::string(55, '-') << "\n";

	for (int id : ids) {
		std::string tel     = db.buscarTelefone(id).value_or("(sem telefone)");
		auto        endereco = db.buscarEndereco(id);
		std::string cidade  = endereco
			? endereco->cidade
			: (db.buscarPorId(id) ? "(sem endereço)" : "(usuário não existe)");

		std::cout << "  " << std::setw(5) << id
				<< std::setw(18) << tel
				<< std::setw(32) << cidade << "\n";
	}
	std::cout << "\n";
}

// ══════════════════════════════════════════════════════════════════════════════
//  DEMO 3 — optional vs exceção vs ponteiro nulo: comparação
// ══════════════════════════════════════════════════════════════════════════════
void demo_comparacao(const BancoDados& db) {
	std::cout << "══════════════════════════════════════════════════════\n";
	std::cout << " DEMO 3 — Comparação de padrões para ausência de valor\n";
	std::cout << "══════════════════════════════════════════════════════\n\n";

	// Padrão antigo 1: código sentinela (-1, 0, "")
	// Ruim: -1 pode ser ID válido; "" email válido; silencioso
	std::cout << "  [RUIM] Sentinela: id=-1 significa 'não encontrado'\n";
	std::cout << "    int id = encontrar_usuario(\"x\"); // -1 se não existe\n";
	std::cout << "    usar(id); // se esquecer de checar: bug silencioso!\n\n";

	// Padrão antigo 2: ponteiro nulo
	// Melhor, mas exige heap allocation e transferência de ownership
	std::cout << "  [RUIM] Ponteiro: Usuario* pode ser nullptr\n";
	std::cout << "    Usuario* u = db.buscar(id); // quem deleta?\n";
	std::cout << "    u->nome; // se nullptr: undefined behavior\n\n";

	// Padrão correto: optional
	std::cout << "  [BOM] optional: ausência é parte do tipo\n";
	auto u = db.buscarPorId(3);
	//  u->nome;  // ERRO de compilação se u não tiver sido checado antes
	if (u) {
		std::cout << "    if (auto u = db.buscarPorId(3))\n";
		std::cout << "      → compilador força o tratamento do caso vazio\n";
		std::cout << "      → sem heap allocation (optional vive na stack)\n";
		std::cout << "      → ownership implícita: optional<T> possui o T\n\n";
	}

	// optional é stack-allocated: sizeof mostra o overhead
	std::cout << "  sizeof(Usuario)          = " << sizeof(Usuario)          << " bytes\n";
	std::cout << "  sizeof(optional<Usuario>)= " << sizeof(std::optional<Usuario>)
			<< " bytes  (overhead = 1 byte de flag 'tem valor?')\n\n";
}

// ══════════════════════════════════════════════════════════════════════════════
//  DEMO 4 — Transformações com optional (map manual, C++17)
// ══════════════════════════════════════════════════════════════════════════════

// Aplica f ao valor dentro do optional, ou propaga nullopt.
// Em C++23 isso vira optional::transform() — aqui fazemos manualmente.
template<typename T, typename F>
auto transform_opt(std::optional<T> opt, F f) -> std::optional<decltype(f(*opt))> {
	if (opt) return f(*opt);
	return std::nullopt;
}

void demo_transform(const BancoDados& db) {
	std::cout << "══════════════════════════════════════════════════════\n";
	std::cout << " DEMO 4 — Transformações em cadeia sobre optional\n";
	std::cout << "══════════════════════════════════════════════════════\n\n";

	// Extrai nome do usuário de ID 2 sem if/else aninhados
	auto nome_id2 = transform_opt(db.buscarPorId(2),
		[](const Usuario& u) { return u.nome; });

	auto nome_id99 = transform_opt(db.buscarPorId(99),
		[](const Usuario& u) { return u.nome; });

	std::cout << "  transform(buscarPorId(2),  pegar nome) = \""
			<< nome_id2.value_or("(vazio)") << "\"\n";
	std::cout << "  transform(buscarPorId(99), pegar nome) = \""
			<< nome_id99.value_or("(vazio)") << "\"\n\n";

	// Encadeia: ID → usuário → email → domínio
	auto dominio = transform_opt(
		transform_opt(db.buscarPorId(1),
			[](const Usuario& u) { return u.email; }),
		[](const std::string& email) {
			auto pos = email.find('@');
			return pos != std::string::npos
				? email.substr(pos + 1)
				: email;
		});

	std::cout << "  ID 1 → email → domínio: \""
			<< dominio.value_or("(não encontrado)") << "\"\n";
	std::cout << "  (em C++23: buscarPorId(1).transform(...).transform(...))\n\n";
}

int main() {
	BancoDados db;
	demo_consumir(db);
	demo_aninhado(db);
	demo_comparacao(db);
	demo_transform(db);
	return 0;
}