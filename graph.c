#include <stdio.h>
#include <unistd.h>

#include <rte_lcore.h>
#include <rte_eal.h>
#include <rte_graph.h>
#include <rte_mbuf.h>
#include <rte_mempool.h>
#include <rte_graph_worker.h>

uint16_t tx_process(struct rte_graph* graph,
    struct rte_node* node, 
    void** obj, 
    uint16_t nb_objs){

    uint16_t num_tx=0;

    for(int i=0; i<nb_objs; i++){
        printf("tx ing the packet no %d\n", i);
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

    uint16_t num_rx=0;

    for(int i=0; i<nb_objs; i++){
        printf("processing packet no %d\n", i);
        //rte_pktmbuf_free(obj[i]);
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


static struct rte_mempool* mem_pool;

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

    rte_graph_t graph_id;
    struct rte_graph* graph;
    struct rte_graph_param graph_conf;
    
    mem_pool = rte_pktmbuf_pool_create(
        "MEMPOOL", 
        8191, 
        256, 
        0, 
        RTE_MBUF_DEFAULT_BUF_SIZE, 
        rte_socket_id()
    );

    if(!mem_pool){
        printf("error while creating the mempool\n");
        return 2;
    }
    printf("mempool created\n");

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
        sleep(1);
    }

    return 0;
}