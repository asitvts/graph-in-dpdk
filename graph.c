/*
DPDK Graph: It abstracts the complexity of inter-core and inter-node communication. 
You define the graph once, and DPDK handles the scheduling of nodes, passing data between them, 
and ensuring that each node runs in the correct order. 
This is great for managing more complex workflows without the need to explicitly manage inter-node communication and synchronization.
*/

#include <stdio.h>
#include <unistd.h>

#include <rte_lcore.h>
#include <rte_eal.h>
#include <rte_graph.h>
#include <rte_mbuf.h>
#include <rte_mempool.h>
#include <rte_graph_worker.h>
#include <rte_ethdev.h>

#include "port_config.c"
#include "parsing.c"



uint16_t tx_process(struct rte_graph* graph,
    struct rte_node* node, 
    void** obj, 
    uint16_t nb_objs){

    uint16_t num_tx=0;

    printf("inside the tx node\n");

    for(int i=0; i<nb_objs; i++){
        printf("tx ing the packet no %d\n", i);

        struct rte_mbuf* packet = obj[i];
        parsing_logic(packet);
        num_tx++;
    }

    return num_tx;
}

static struct rte_node_register tx_node = {
    .name = "tx_node",
    .nb_edges=0,
    .process= tx_process,
    .id=1,
    .next_nodes={NULL},
}; 

static void __attribute__((constructor)) rte_tx_process_node(void){
    __rte_node_register(&tx_node);
    printf("tx registration done\n");
}






uint16_t rx_process(struct rte_graph* graph,
    struct rte_node* node, 
    void** obj, 
    uint16_t nb_objs){

    //printf("inside the source node\n");

    uint16_t num_rx=0;

    struct rte_mbuf* buf[32];
    uint16_t received = rte_eth_rx_burst(0, 0, buf, 32);
    if(received>0){
        for(int i=0; i<received; i++){
            printf("rxed packet no %d in the current burst\n", i);

            obj[num_rx]= (void*)buf[i];

            num_rx++;
        }
        //printf("---one iteration of rx node done---\n");
    }
    return num_rx;
}


static struct rte_node_register rx_node={
    .name="rx_node",
    .nb_edges = 1,
    .id=0,
    .process = rx_process,
    .next_nodes = { [0]="tx_node" },  // Correct reference to tx_node
    .flags = RTE_NODE_SOURCE_F,
};

static void __attribute__((constructor))register_rx_process_node(void){
    __rte_node_register(&rx_node);
    printf("rx registration done\n");
}


//static struct rte_mempool* mem_pool;

int main(int argc, char** argv){
    printf("Initializing EAL...\n");
    int ret=rte_eal_init(argc,argv);
    if(ret<0){
        printf("error in rte_eal_init\n");
        return 1;
    }
    printf("Initializing EAL DONE\n");

    argc-=ret;
    argv+=ret;

    configure_port(0,1,1);

    rte_graph_t graph_id;
    struct rte_graph* graph;
    struct rte_graph_param graph_conf;
    
    // mem_pool = rte_pktmbuf_pool_create(
    //     "MEMPOOL", 
    //     8191, 
    //     256, 
    //     0, 
    //     RTE_MBUF_DEFAULT_BUF_SIZE, 
    //     rte_socket_id()
    // );

    // if(!mem_pool){
    //     printf("error while creating the mempool\n");
    //     return 2;
    // }
    // printf("mempool created\n");

    memset(&graph_conf, 0, sizeof(graph_conf));

    const char* node_patterns[] = {"rx_node"};
    graph_conf.node_patterns=node_patterns;
    graph_conf.nb_node_patterns=1;


    graph_id = rte_graph_create("MY_GRAPH", &graph_conf);
    if(graph_id==RTE_GRAPH_ID_INVALID){
        printf("invalid graph id returned\n");
        return 3;
    }

    printf("Graph created successfully with ID %u\n", graph_id);

    graph = rte_graph_lookup("MY_GRAPH");
    if(graph == NULL){
        printf("error fetchign the graph MY_GRAPH using lookup");
        return 4;
    }

    int lcore_id=(int)rte_lcore_id();
    printf("running graph on lcore %d\n", lcore_id);

    while(1){
        rte_graph_walk(graph);
        /*
        Once a node is ready, rte_graph_walk() calls the node’s process() function, 
        passing the appropriate data (usually packets in the form of rte_mbuf or similar objects) to the node for processing
        */
        usleep(10000);
    }

    return 0;
}