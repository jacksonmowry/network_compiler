#include "framework.hpp"
#include <fstream>

using namespace std;
using namespace neuro;
using nlohmann::json;

Network *load_network(Processor **pp, const json &network_json) {
    Network *net;
    json proc_params;
    string proc_name;
    Processor *p;

    net = new Network();
    net->from_json(network_json);

    p = *pp;
    if (p == nullptr) {
        proc_params = net->get_data("proc_params");
        proc_name = net->get_data("other")["proc_name"];
        p = Processor::make(proc_name, proc_params);
        *pp = p;
    }

    if (p->get_network_properties().as_json() !=
        net->get_properties().as_json()) {
        fprintf(stderr,
                "%s: load_network: Network and processor properties do not "
                "match.\n",
                __FILE__);
        return nullptr;
    }

    if (!p->load_network(net)) {
        fprintf(stderr, "%s: load_network: Failed to load network.\n",
                __FILE__);
        return nullptr;
    }

    return net;
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "usage: %s network.json\n", argv[0]);
        return 1;
    }

    json network_json;
    vector<string> json_source = {argv[1]};
    ifstream fin(argv[1]);
    fin >> network_json;

    Processor *p = nullptr;
    Network *n = load_network(&p, network_json);

    if (!n) {
        fprintf(stderr, "Failed to load network\n");
        return 1;
    }

    size_t max_delay = 0;
    n->make_sorted_node_vector();
    for (Node *node : n->sorted_node_vector) {
        for (Edge *edge : node->outgoing) {
            if (edge->get("Delay") > max_delay) {
                max_delay = edge->get("Delay");
            }
        }
    }

    size_t table_rows = 1 << (int)ceil(sqrt(max_delay + 1));

    printf("#include <stdint.h>\n");
    printf("#include <stddef.h>\n");
    printf("#include <string.h>\n");
    printf("#include <stdbool.h>\n");
    printf("\n");
    printf("#define NUM_INPUTS %u\n", n->num_inputs());
    printf("#define NUM_OUTPUTS %u\n", n->num_outputs());
    printf("#define TRACKED_TIMESTEPS %zu\n", table_rows);
    printf("\n");
    printf("int16_t charge_table[%zu][%zu] = {0};\n", table_rows,
           n->num_nodes());
    printf("uint16_t fire_count[%zu] = {0};\n", (size_t)n->num_outputs());
    printf("\n");
    printf("size_t timestep = 0;\n");
    printf("\n");
    // RUN
    printf("void run(size_t timesteps) {\n");
    printf("\tfor (size_t step = 0; step < timesteps; step++) {\n");
    printf("\t\tsize_t internal_ts = (timestep + step) %% %zu;\n", table_rows);
    printf("\t\tbool fired;\n");
    printf("\n");
    for (Node *node : n->sorted_node_vector) {
        int16_t neuron_threshold = node->get("Threshold");
        printf("\t\t// Neuron %u\n", node->id);
        // printf("\t\tif (charge_table[internal_ts][%zu] >= %hu) {\n",
        //        (size_t)node->id, neuron_threshold);
        // Neuron fires
        printf("\t\tfired = charge_table[internal_ts][%zu] >= %hu;\n",
               (size_t)node->id, neuron_threshold);
        if (node->is_output()) {
            printf("\t\tfire_count[%zu] += fired;\n", (size_t)node->output_id);
        }
        if (node->is_output() && node->outgoing.size() > 0) {
            printf("\n");
        }
        if (node->outgoing.size() > 0) {
            for (Edge *edge : node->outgoing) {
                printf("\t\tcharge_table[(internal_ts + %hu) %% %zu][%u] += "
                       "fired ? %hd : 0;\n",
                       (uint16_t)edge->get("Delay"), table_rows, edge->to->id,
                       (int16_t)edge->get("Weight"));
            }
        }
        // printf("\t\t}\n");
    }
    printf("\n");
    printf(
        "\t\tmemset(&charge_table[internal_ts], 0, sizeof(int16_t) * %zu);\n",
        n->num_nodes());
    printf("\t}\n");
    printf("\n");
    printf("\ttimestep += timesteps;\n");
    printf("}\n");
}
