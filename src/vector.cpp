/* ********************************************************************************** */
/*                                                                                    */
/*                                                      :::::::::: :::::::::   :::::: */
/*   vector.cpp                                        :+:        :+:    :+: :+:    : */
/*                                                    +:+        +:+    +:+ +:+       */
/*   By: flaviobc <github.com/GitFlaviobc>           :#::+::#   +#++:++#+  +#+        */
/*                                                  +#+        +#+    +#+ +#+         */
/*   Created: 2026/06/12 17:19:27 by flaviobc      #+#        #+#    #+# #+#    #+#   */
/*   Updated: 2026/06/12 17:25:21 by flaviobc     ###        #########   ########     */
/*                                                                                    */
/* ********************************************************************************** */

#include <iostream>
#include <vector>
#include <string>
#include <iomanip>

// ─── Estrutura de evento de log ───────────────────────────────────────────────
struct LogEvent {
	std::string nivel;   // "INFO", "WARN", "ERROR"
	std::string mensagem;
};

// ─── Imprime o estado interno do vector ──────────────────────────────────────
// Aqui está o coração da demonstração: endereço do buffer interno muda
// sempre que o vector precisa realocar para crescer.
void inspecionar(const std::vector<LogEvent>& v, const std::string& label) {
	// data() retorna o ponteiro para o array interno no heap
	std::cout << std::left
			<< std::setw(22) << label
			<< "  size="     << std::setw(3) << v.size()
			<< "  capacity=" << std::setw(3) << v.capacity()
			<< "  &data[0]=" << static_cast<const void*>(v.data())
			<< "\n";
}

// ─── Buffer circular de log com capacidade máxima ────────────────────────────
// Quando cheio, descarta os eventos mais antigos (overwrite circular).
// Internamente ainda é um std::vector — apenas a lógica de escrita é circular.
class LogBuffer {
public:
	explicit LogBuffer(std::size_t capacidade)
		: capacidade_(capacidade), head_(0), cheio_(false)
	{
		// reserve() aloca memória antecipada SEM mudar size.
		// Evita realocações durante o uso normal do buffer.
		buffer_.reserve(capacidade);
		std::cout << "[LogBuffer] reserve(" << capacidade << ") chamado.\n"
				<< "            size=" << buffer_.size()
				<< "  capacity=" << buffer_.capacity() << "\n\n";
	}

	void push(LogEvent ev) {
		if (buffer_.size() < capacidade_) {
			// Ainda há espaço: cresce normalmente com push_back.
			// Nenhuma realocação ocorre pois já fizemos reserve().
			buffer_.push_back(std::move(ev));
		} else {
			// Buffer cheio: sobrescreve a posição mais antiga (head_).
			cheio_ = true;
			buffer_[head_] = std::move(ev);
			head_ = (head_ + 1) % capacidade_;   // avança o ponteiro circular
		}
	}

	// Retorna eventos na ordem cronológica (do mais antigo ao mais novo)
	void imprimir() const {
		std::cout << "  ┌─ log (mais antigo → mais novo) ─────────────────\n";
		std::size_t n    = buffer_.size();
		std::size_t inicio = cheio_ ? head_ : 0;
		for (std::size_t i = 0; i < n; ++i) {
			const auto& e = buffer_[(inicio + i) % n];
			std::cout << "  │ [" << e.nivel << "] " << e.mensagem << "\n";
		}
		std::cout << "  └─────────────────────────────────────────────────\n";
	}

	const std::vector<LogEvent>& raw() const { return buffer_; }

private:
	std::vector<LogEvent> buffer_;
	std::size_t           capacidade_;
	std::size_t           head_;       // próxima posição a sobrescrever
	bool                  cheio_;
};

// ─── Demonstração 1: realocação espontânea sem reserve() ─────────────────────
// Mostra como o endereço interno muda cada vez que o vector dobra de capacidade.
void demo_realocacao() {
	std::cout << "══════════════════════════════════════════════════════\n";
	std::cout << " DEMO 1 — Realocação automática (sem reserve)\n";
	std::cout << "══════════════════════════════════════════════════════\n";

	std::vector<LogEvent> v;
	// Começa vazio: capacity() é 0 (implementação-dependente, geralmente 0 ou 1)
	inspecionar(v, "inicial (vazio)");

	for (int i = 1; i <= 10; ++i) {
		std::size_t cap_antes = v.capacity();
		v.push_back({"INFO", "evento #" + std::to_string(i)});

		// Só imprime quando a capacidade mudou — ou seja, houve realocação
		if (v.capacity() != cap_antes) {
			std::string label = "push #" + std::to_string(i) + " → REALLOC";
			inspecionar(v, label);
		}
	}

	std::cout << "\nObserve: capacity dobra a cada realocação (1→2→4→8→16).\n"
			<< "O endereço &data[0] muda — todos os iteradores anteriores\n"
			<< "ficam INVÁLIDOS após cada realocação!\n\n";
}

// ─── Demonstração 2: reserve() previne realocações ───────────────────────────
void demo_reserve() {
	std::cout << "══════════════════════════════════════════════════════\n";
	std::cout << " DEMO 2 — reserve() evita realocações\n";
	std::cout << "══════════════════════════════════════════════════════\n";

	std::vector<LogEvent> v;
	v.reserve(10);                        // aloca para 10 de uma vez
	inspecionar(v, "após reserve(10)");

	for (int i = 1; i <= 10; ++i) {
		v.push_back({"WARN", "evento #" + std::to_string(i)});
	}
	inspecionar(v, "após 10 push_backs");

	std::cout << "\nO endereço não mudou: zero realocações, zero cópias extras.\n\n";
}

// ─── Demonstração 3: LogBuffer circular com capacidade 5 ─────────────────────
void demo_circular() {
	std::cout << "══════════════════════════════════════════════════════\n";
	std::cout << " DEMO 3 — LogBuffer circular (capacidade = 5)\n";
	std::cout << "══════════════════════════════════════════════════════\n";

	LogBuffer buf(5);

	// Preenche o buffer até a capacidade
	buf.push({"INFO",  "servidor iniciado"});
	buf.push({"INFO",  "conexão aceita: 192.168.1.10"});
	buf.push({"WARN",  "latência alta: 320ms"});
	buf.push({"ERROR", "timeout na query #42"});
	buf.push({"INFO",  "retry bem-sucedido"});

	std::cout << "Buffer cheio (5/5):\n";
	buf.imprimir();
	inspecionar(buf.raw(), "estado interno");

	// Novos eventos sobrescrevem os mais antigos — sem nova alocação
	std::cout << "\nInserindo 3 novos eventos (buffer circular sobrescreve):\n";
	buf.push({"WARN",  "memória em 85%"});
	buf.push({"ERROR", "disco quase cheio"});
	buf.push({"INFO",  "backup concluído"});

	buf.imprimir();
	inspecionar(buf.raw(), "estado interno");

	std::cout << "\nO endereço não mudou: buffer circular reutiliza o array.\n";
}

int main() {
	demo_realocacao();
	demo_reserve();
	demo_circular();
	return 0;
}