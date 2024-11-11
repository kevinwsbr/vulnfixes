/*=============
* GLOBAL VARS
* ============*/
var eventGraph;
var dataHandler;
var mispInteraction;
var nodes = new vis.DataSet();
var edges = new vis.DataSet();

var typeaheadDataSearch;
var event_last_change = $('#eventgraph_network').data('event-timestamp');
var scope_id = $('#eventgraph_network').data('event-id');
var user_email = $('#eventgraph_network').data('user-email');
var container = document.getElementById('eventgraph_network');
var user_manipulation = $('#eventgraph_network').data('user-manipulation');
var is_siteadmin = $('#eventgraph_network').data('is-site-admin');
var root_id_attr = "rootNode:attribute";
var root_id_object = "rootNode:object";
var root_id_tag = "rootNode:tag";
var root_id_keyType = "rootNode:keyType";
var mapping_root_id_to_type = {};
mapping_root_id_to_type[root_id_attr] = 'attribute';
mapping_root_id_to_type[root_id_object] = 'object';
mapping_root_id_to_type[root_id_tag] = 'tag';
mapping_root_id_to_type[root_id_keyType] = 'keyType';
var root_node_x_pos = 800;
var cluster_expand_threshold = 100;
var nodes_ask_threshold = 300;

/*=========
* CLASSES
* ========*/
// network class (handle the event graph manipulation and events)
class EventGraph {
    constructor(network_options, nodes, edges) {
        this.mapping_meta_fa = new Map();
        this.mapping_meta_fa.set('file', {"meta-category": "file","fa_text": "file","fa-hex": "f15b"});
        this.mapping_meta_fa.set('financial', {"meta-category": "financial","fa_text": "money-bil-alt","fa-hex": "f09d"});
        this.mapping_meta_fa.set('network', {"meta-category": "network","fa_text": "server","fa-hex": "f233"});
        this.mapping_meta_fa.set('misc', {"meta-category": "misc","fa_text": "cube","fa-hex": "f1b2"});
        
        this.network_options = network_options;
        this.scope_name;
        this.scope_keyType;
        this.globalCounter = 0;
        this.first_draw = true;
        this.can_be_fitted_again = true;
        this.root_node_shown = false;
        this.is_filtered = false;
        this.menu_scope = this.init_scope_menu();
        this.menu_physic = this.init_physic_menu();
        this.menu_display = this.init_display_menu();
        this.menu_filter = this.init_filter_menu();
        this.menu_canvas = this.init_canvas_menu();
        this.menu_import = this.init_import_menu();
        this.menu_history = this.init_history_menu();
        this.new_edges_for_unreferenced_nodes = [];
        this.layout = 'default';
        this.solver = 'barnesHut';
        this.backup_connection_edges = {};
        this.nodes = nodes;
        this.edges = edges;
        var data = {
            nodes: this.nodes,
            edges: this.edges
        };
        this.hiddenNode = new vis.DataSet();
        this.object_templates = {};
        this.canvasContext;

        this.cluster_index = 0;
        this.clusters = [];

        this.extended_event_color_mapping = {};
        this.extended_event_points = {};

        this.network = new vis.Network(container, data, this.network_options);
        this.add_unreferenced_root_node();

        this.bind_listener();
    }

    // ... rest of the class methods ...

}

// ... rest of the code ...
