/* ********************************************************************************** */
/*                                                                                    */
/*                                                      :::::::::: :::::::::   :::::: */
/*   get_holds.cpp                                     :+:        :+:    :+: :+:    : */
/*                                                    +:+        +:+    +:+ +:+       */
/*   By: flaviobc <github.com/GitFlaviobc>           :#::+::#   +#++:++#+  +#+        */
/*                                                  +#+        +#+    +#+ +#+         */
/*   Created: 2026/06/12 17:30:15 by flaviobc      #+#        #+#    #+# #+#    #+#   */
/*   Updated: 2026/06/12 17:30:23 by flaviobc     ###        #########   ########     */
/*                                                                                    */
/* ********************************************************************************** */

#include <iostream>
#include <variant>
#include <vector>
#include <string>
#include <cstdint>
#include <iomanip>
#include <sstream>
#include <cassert>
#include <stdexcept>
#include <map>
#include <optional>

// =====================================================================
//  PARTE 1 -- Definicao do payload de rede
//
//  Payloads de protocolo chegam como bytes e podem conter tipos
//  diferentes dependendo do campo. Sem variant, a abordagem classica
//  seria uma union + enum manual, ou void* + cast, ambas inseguras.
//
//  Com variant<int,string,vector<uint8_t>>:
//    - int            : status codes, versoes, contadores
//    - string         : nomes, tokens, mensagens de erro
//    - vector<uint8_t>: dados binarios brutos (imagem, chave, hash)
//
//  So UM tipo esta ativo por vez. O compilador impede acesso ao errado.
// =====================================================================

using Bytes  = std::vector<uint8_t>;
using Valor  = std::variant<int, std::string, Bytes>;

// Tipo de campo: descreve o que ESPERAMOS em cada posicao do payload
enum class TipoCampo { Inteiro, Texto, Binario };

std::string str(TipoCampo t) {
	switch(t) {
		case TipoCampo::Inteiro: return "int";
		case TipoCampo::Texto:   return "string";
		case TipoCampo::Binario: return "bytes";
	} return "?";
}

// Schema: nome do campo -> tipo esperado
struct CampoSchema {
	std::string nome;
	TipoCampo   tipo_esperado;
	bool        obrigatorio = true;
};

// Payload: mapa de nome -> valor (o tipo real pode estar errado)
using Payload = std::map<std::string, Valor>;

// =====================================================================
//  PARTE 2 -- Utilitarios de inspecao e exibicao
// =====================================================================

// Retorna o nome do tipo ATIVO no variant (index() -> nome)
std::string tipo_ativo(const Valor& v) {
	switch (v.index()) {
		case 0: return "int";
		case 1: return "string";
		case 2: return "bytes";
	} return "?";
}

// Converte Bytes para hex compacto: "de ad be ef ..."
std::string hex(const Bytes& b, std::size_t max = 8) {
	std::ostringstream ss;
	ss << std::hex << std::uppercase;
	for (std::size_t i = 0; i < std::min(b.size(), max); ++i) {
		if (i > 0) ss << " ";
		ss << std::setw(2) << std::setfill('0') << static_cast<int>(b[i]);
	}
	if (b.size() > max) ss << " ...(" << std::dec << b.size() << " bytes)";
	return ss.str();
}

// Exibe qualquer Valor sem saber o tipo de antemao
void exibir_valor(const Valor& v) {
	// holds_alternative<T>: pergunta booleana sobre o tipo ativo
	if (std::holds_alternative<int>(v)) {
		std::cout << std::get<int>(v) << "  [int]";

	} else if (std::holds_alternative<std::string>(v)) {
		std::cout << '"' << std::get<std::string>(v) << '"' << "  [string]";

	} else if (std::holds_alternative<Bytes>(v)) {
		const auto& b = std::get<Bytes>(v);
		std::cout << "0x" << hex(b) << "  [bytes, n=" << b.size() << "]";
	}
}

// =====================================================================
//  PARTE 3 -- Validador de payload
//
//  Demonstra as tres formas de extrair valor de um variant:
//
//  A) std::get<T>(v)          -- lanca std::bad_variant_access se errado
//  B) std::get_if<T>(&v)      -- retorna T* ou nullptr se errado (SEGURO)
//  C) std::holds_alternative<T>(v) -- so verifica, nao extrai
// =====================================================================

struct ResultadoValidacao {
	bool        aprovado = true;
	std::string campo;
	std::string esperado;
	std::string recebido;
	std::string mensagem;
};

class ValidadorPayload {
	std::vector<CampoSchema> schema_;

public:
	explicit ValidadorPayload(std::vector<CampoSchema> schema)
		: schema_(std::move(schema)) {}

	// Valida um payload inteiro contra o schema
	std::vector<ResultadoValidacao> validar(const Payload& payload) const {
		std::vector<ResultadoValidacao> resultados;

		for (const auto& campo : schema_) {
			ResultadoValidacao r;
			r.campo    = campo.nome;
			r.esperado = str(campo.tipo_esperado);

			auto it = payload.find(campo.nome);

			// Campo ausente
			if (it == payload.end()) {
				if (campo.obrigatorio) {
					r.aprovado  = false;
					r.recebido  = "(ausente)";
					r.mensagem  = "campo obrigatorio nao encontrado";
				}
				resultados.push_back(r);
				continue;
			}

			const Valor& v = it->second;
			r.recebido = tipo_ativo(v);

			// ── Extracao segura com get_if ─────────────────────────────
			// get_if<T>(&v) retorna T* se T for o tipo ativo, nullptr caso contrario.
			// Nunca lanca excecao -- o ponteiro e' a sinalizacao.

			bool tipo_correto = false;
			switch (campo.tipo_esperado) {
				case TipoCampo::Inteiro:
					// get_if<int>: retorna int* ou nullptr
					tipo_correto = (std::get_if<int>(&v) != nullptr);
					break;
				case TipoCampo::Texto:
					tipo_correto = (std::get_if<std::string>(&v) != nullptr);
					break;
				case TipoCampo::Binario:
					tipo_correto = (std::get_if<Bytes>(&v) != nullptr);
					break;
			}

			if (!tipo_correto) {
				r.aprovado = false;
				r.mensagem = "tipo errado: esperado " + r.esperado
						+ ", recebido " + r.recebido;
			}

			resultados.push_back(r);
		}

		return resultados;
	}

	// Imprime relatorio de validacao
	static void relatorio(const std::vector<ResultadoValidacao>& res) {
		bool tudo_ok = true;
		for (auto& r : res) if (!r.aprovado) { tudo_ok = false; break; }

		std::cout << "  Status: " << (tudo_ok ? "OK  -- payload valido"
											: "ERRO -- payload invalido") << "\n";

		for (const auto& r : res) {
			std::cout << "  " << (r.aprovado ? "  OK" : "ERRO")
					<< "  " << std::left << std::setw(16) << r.campo
					<< " esperado=" << std::setw(8) << r.esperado
					<< " recebido=" << std::setw(8) << r.recebido;
			if (!r.mensagem.empty())
				std::cout << "  -> " << r.mensagem;
			std::cout << "\n";
		}
		std::cout << "\n";
	}
};

// =====================================================================
//  PARTE 4 -- Extracoes tipadas apos validacao
//
//  Demonstra o padrao correto: valida primeiro, extrai depois.
// =====================================================================

// Extrai int ou loga erro -- usa get_if (nunca lanca)
std::optional<int> extrair_int(const Payload& p, const std::string& campo) {
	auto it = p.find(campo);
	if (it == p.end()) return std::nullopt;

	// get_if: ponteiro valido se int, nullptr se outro tipo
	if (const int* ptr = std::get_if<int>(&it->second)) {
		return *ptr;   // desreferencia o ponteiro -- seguro aqui
	}
	return std::nullopt;
}

std::optional<std::string> extrair_str(const Payload& p, const std::string& campo) {
	auto it = p.find(campo);
	if (it == p.end()) return std::nullopt;
	if (const std::string* ptr = std::get_if<std::string>(&it->second))
		return *ptr;
	return std::nullopt;
}

std::optional<Bytes> extrair_bytes(const Payload& p, const std::string& campo) {
	auto it = p.find(campo);
	if (it == p.end()) return std::nullopt;
	if (const Bytes* ptr = std::get_if<Bytes>(&it->second))
		return *ptr;
	return std::nullopt;
}

// =====================================================================
//  DEMO 1 -- as tres APIs: get, get_if, holds_alternative
// =====================================================================
void demo_apis() {
	std::cout << "=====================================================\n";
	std::cout << " DEMO 1 -- get vs get_if vs holds_alternative\n";
	std::cout << "=====================================================\n\n";

	Valor v = std::string("token-abc-123");

	// A) holds_alternative<T> -- so pergunta, nao extrai
	std::cout << "  v = string(\"token-abc-123\")\n\n";
	std::cout << "  holds_alternative<int>(v)    = "
			<< std::boolalpha << std::holds_alternative<int>(v) << "\n";
	std::cout << "  holds_alternative<string>(v) = "
			<< std::holds_alternative<std::string>(v) << "\n";
	std::cout << "  holds_alternative<Bytes>(v)  = "
			<< std::holds_alternative<Bytes>(v) << "\n\n";

	// B) get_if<T>(&v) -- extrai sem risco: retorna ponteiro ou nullptr
	std::cout << "  get_if<string>(&v) = ";
	if (const std::string* p = std::get_if<std::string>(&v)) {
		std::cout << "ptr valido -> \"" << *p << "\"\n";
	} else {
		std::cout << "nullptr\n";
	}

	std::cout << "  get_if<int>(&v)    = ";
	if (const int* p = std::get_if<int>(&v)) {
		std::cout << "ptr valido -> " << *p << "\n";
	} else {
		std::cout << "nullptr  (tipo errado -- sem excecao)\n";
	}

	// C) get<T>(v) -- extrai assumindo que o tipo e' T, lanca se errar
	std::cout << "\n  get<string>(v)     = \"" << std::get<std::string>(v) << "\"\n";
	std::cout << "  get<int>(v)        = ";
	try {
		std::cout << std::get<int>(v) << "\n";
	} catch (const std::bad_variant_access& e) {
		std::cout << "std::bad_variant_access lancada! -> " << e.what() << "\n";
	}

	// D) get<N>(v) por indice -- alternativa ao tipo
	std::cout << "\n  get<1>(v) por indice = \""
			<< std::get<1>(v) << "\"  (indice 1 = string)\n\n";

	std::cout << "  Resumo:\n"
			<< "    holds_alternative<T> -> bool       : so verifica\n"
			<< "    get_if<T>(&v)        -> T* ou null : seguro, sem excecao\n"
			<< "    get<T>(v)            -> T& ou throw: rapido, assume certo\n"
			<< "    get<N>(v)            -> T& ou throw: por indice\n\n";
}

// =====================================================================
//  DEMO 2 -- protocolo de autenticacao simulado
// =====================================================================
void demo_protocolo() {
	std::cout << "=====================================================\n";
	std::cout << " DEMO 2 -- Protocolo de autenticacao (AUTH_REQ)\n";
	std::cout << "=====================================================\n\n";

	// Schema do pacote AUTH_REQ
	ValidadorPayload validador({
		{"version",    TipoCampo::Inteiro,  true },
		{"username",   TipoCampo::Texto,    true },
		{"session_id", TipoCampo::Texto,    true },
		{"token",      TipoCampo::Binario,  true },
		{"flags",      TipoCampo::Inteiro,  false},
	});

	// -- Payload A: valido --------------------------------------------
	std::cout << "  [Payload A] -- AUTH_REQ valido:\n";
	Payload pa = {
		{"version",    Valor{2}},
		{"username",   Valor{std::string("carlos")}},
		{"session_id", Valor{std::string("sess-9f3a-bc12")}},
		{"token",      Valor{Bytes{0xDE,0xAD,0xBE,0xEF,0x01,0x23,0x45,0x67}}},
		{"flags",      Valor{7}},
	};
	std::cout << "  Campos:\n";
	for (auto& [k,v] : pa) {
		std::cout << "    " << std::left << std::setw(14) << k << " = ";
		exibir_valor(v); std::cout << "\n";
	}
	std::cout << "\n";
	ValidadorPayload::relatorio(validador.validar(pa));

	// Extracao tipada pos-validacao
	auto ver  = extrair_int(pa, "version");
	auto user = extrair_str(pa, "username");
	auto tok  = extrair_bytes(pa, "token");
	std::cout << "  Extracao pos-validacao:\n";
	std::cout << "    version  = " << ver.value_or(-1) << "\n";
	std::cout << "    username = " << user.value_or("(?)") << "\n";
	std::cout << "    token    = 0x" << hex(tok.value_or(Bytes{})) << "\n\n";

	// -- Payload B: tipos errados ------------------------------------
	std::cout << "  [Payload B] -- tipos errados (ataque de tipo):\n";
	Payload pb = {
		{"version",    Valor{std::string("dois")}},      // string onde esperava int
		{"username",   Valor{Bytes{0x41,0x41,0x41}}},    // bytes onde esperava string
		{"session_id", Valor{std::string("ok")}},
		{"token",      Valor{42}},                        // int onde esperava bytes
	};
	std::cout << "  Campos:\n";
	for (auto& [k,v] : pb) {
		std::cout << "    " << std::left << std::setw(14) << k << " = ";
		exibir_valor(v); std::cout << "\n";
	}
	std::cout << "\n";
	ValidadorPayload::relatorio(validador.validar(pb));

	// -- Payload C: campo obrigatorio ausente ------------------------
	std::cout << "  [Payload C] -- token ausente:\n";
	Payload pc = {
		{"version",    Valor{1}},
		{"username",   Valor{std::string("ana")}},
		{"session_id", Valor{std::string("sess-0000")}},
		// token ausente!
	};
	ValidadorPayload::relatorio(validador.validar(pc));
}

// =====================================================================
//  DEMO 3 -- visitor sobre o payload (prepara para o projeto 09)
// =====================================================================
void demo_visitor() {
	std::cout << "=====================================================\n";
	std::cout << " DEMO 3 -- std::visit sobre cada campo do payload\n";
	std::cout << "=====================================================\n\n";

	Payload p = {
		{"status",   Valor{200}},
		{"body",     Valor{std::string("OK")}},
		{"checksum", Valor{Bytes{0xFA,0xCE,0xB0,0x0C}}},
	};

	// Visitor que serializa qualquer Valor para string legivel
	auto serializar = [](const Valor& v) -> std::string {
		return std::visit([](const auto& x) -> std::string {
			using T = std::decay_t<decltype(x)>;
			if      constexpr (std::is_same_v<T, int>)         return std::to_string(x);
			else if constexpr (std::is_same_v<T, std::string>) return '"' + x + '"';
			else {
				std::ostringstream ss;
				ss << "0x" << std::hex << std::uppercase;
				for (uint8_t b : x) ss << std::setw(2) << std::setfill('0') << (int)b;
				return ss.str();
			}
		}, v);
	};

	// Visitor que calcula "peso" do campo em bytes
	auto tamanho_bytes = [](const Valor& v) -> std::size_t {
		return std::visit([](const auto& x) -> std::size_t {
			using T = std::decay_t<decltype(x)>;
			if      constexpr (std::is_same_v<T, int>)         return sizeof(int);
			else if constexpr (std::is_same_v<T, std::string>) return x.size();
			else                                                 return x.size();
		}, v);
	};

	std::cout << "  Payload serializado (visitor):\n";
	std::size_t total = 0;
	for (const auto& [k, v] : p) {
		std::string ser = serializar(v);
		std::size_t sz  = tamanho_bytes(v);
		total += sz;
		std::cout << "    " << std::left << std::setw(12) << k
				<< " = " << std::setw(24) << ser
				<< "  (" << sz << " bytes)\n";
	}
	std::cout << "    " << std::string(48, '-') << "\n";
	std::cout << "    Total payload: " << total << " bytes\n\n";

	std::cout << "  Nota: std::visit com lambda generica (auto& x) + if constexpr\n"
			<< "  e o padrao moderno para tratar todos os tipos de um variant.\n"
			<< "  O projeto 09 (std::visit) aprofunda exatamente isso.\n\n";
}

// =====================================================================
//  DEMO 4 -- get_if encadeado: extrai campo de campo
// =====================================================================
void demo_get_if_encadeado() {
	std::cout << "=====================================================\n";
	std::cout << " DEMO 4 -- get_if encadeado: extracao sem excecao\n";
	std::cout << "=====================================================\n\n";

	// Simula 5 payloads chegando da rede, tipos variaveis
	std::vector<Payload> pacotes = {
		{{"code", Valor{200}},    {"msg", Valor{std::string("OK")}}},
		{{"code", Valor{404}},    {"msg", Valor{std::string("Not Found")}}},
		{{"code", Valor{std::string("err")}}, {"msg", Valor{std::string("bad")}}}, // code errado
		{{"code", Valor{500}},    {"data", Valor{Bytes{0x01,0x02}}}}, // sem msg
		{{"code", Valor{201}},    {"msg", Valor{42}}},  // msg tem tipo errado
	};

	std::cout << "  Processando " << pacotes.size() << " pacotes:\n\n";
	std::cout << "  " << std::left
			<< std::setw(5) << "#"
			<< std::setw(10) << "code"
			<< std::setw(20) << "msg"
			<< "observacao\n";
	std::cout << "  " << std::string(60, '-') << "\n";

	for (std::size_t i = 0; i < pacotes.size(); ++i) {
		const Payload& pkt = pacotes[i];

		// Extracao segura com get_if -- nunca lanca
		std::string code_str = "(ausente)";
		if (auto it = pkt.find("code"); it != pkt.end()) {
			if (const int* p = std::get_if<int>(&it->second))
				code_str = std::to_string(*p);
			else
				code_str = "(tipo=" + tipo_ativo(it->second) + ")";
		}

		std::string msg_str = "(ausente)";
		std::string obs     = "ok";
		if (auto it = pkt.find("msg"); it != pkt.end()) {
			if (const std::string* p = std::get_if<std::string>(&it->second))
				msg_str = *p;
			else {
				msg_str = "(tipo=" + tipo_ativo(it->second) + ")";
				obs = "AVISO: msg com tipo errado";
			}
		}

		if (code_str.find("tipo=") != std::string::npos)
			obs = "ERRO: code com tipo errado";

		std::cout << "  " << std::setw(5) << (i+1)
				<< std::setw(10) << code_str
				<< std::setw(20) << msg_str
				<< obs << "\n";
	}

	std::cout << "\n  get_if nunca lancou excecao -- cada extrafcao retornou\n"
			<< "  um ponteiro valido ou nullptr, tratado inline.\n\n";
}

int main() {
	demo_apis();
	demo_protocolo();
	demo_visitor();
	demo_get_if_encadeado();
	return 0;
}
