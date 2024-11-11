 var network_options = {
    autoResize: true,
    height: '100%',
    width: '100%',
    layout: {
        randomSeed: 2495673, // seed for random
        improvedLayout:true,
        hierarchical: {
            enabled:false,
            levelSeparation: 300,
            nodeSpacing: 100,
            treeSpacing: 200,
            blockShifting: true, // shifts blocks (i.e. whole levels) on the diagonal try to avoid any overlap
            edgeMinimization: true,
            parentCentralization: true,
            direction: 'LR',        // UD, DU, LR, RL
            sortMethod: 'directed',  // hubsize, directed
            shakeTowards: 'leaves'  // roots, leaves
          }
    },
    interaction: {
        navigationButtons: true,
        keyboard: {
            enabled: true,
            bindToWindow: false,
            autoFocus: true
        },
        hoverConnectedEdges: true,
        tooltipDelay: 200,
        zoomView: true // when zooming, the view (the canvas) is centered around the middle of the camera.
    },
    groups: {
        object: {
            color:{background:'#f89b1e'},
            borderWidthSelected:3
        },
        attribute: {
            shape: 'dot',
            size: 20,
            color:{background:'#4db6ac'},
            borderWidthSelected:3
        },
        tag: {
            color:{background:'#9fa8da'},
            borderWidthSelected:3
        },
        keyType: {
            color:{background:'#ffab91'},
            borderWidthSelected:3
        }
    },
    nodes: {
        shape: 'box',
        scaling: {
          min: 20,
          max: 50
        },
        font: {
            size: 18, // px
            background: 'rgba(255, 255, 255, 0.7)'
        },
        mass: 5,
        physics: false
    }
};
var default_layout_option = $.extend(true, {}, network_options);
var chosen_options = {
    max_shown_results: 20,
    inherit_select_classes: true
}
var max_displayed_char = 32;
var progressbar_length = 3; // divided by 100
var loadingText_fetching = 'Fetching data';
var loadingText_creating = 'Constructing network';
var loadingText_redrawing = 'Redrawing network';

var shortcut_text = "<b>V</b> Center camera"
+ "\n<b>X</b> Expand node"
+ "\n<b>C</b> Collapse node"
+ "\n<b>SHIFT+E</b> Edit node"
+ "\n<b>SHIFT+F</b> Search for value"
+ "\n<b>SHIFT</b> Hold to add a reference"
+ "\n<b>DEL</b> Delete selected item"
+ "\n<b>RIGHT-CLICK</b> Open contextual menu";

function global_processProperties(clusterOptions, childNodes) {
    var concerned_root_node;
    var that = eventGraph;
    that.cluster_index = that.cluster_index + 1;
    var childrenCount = 0;
    for (var i = 0; i < childNodes.length; i++) {
        var childNodeID = childNodes[i].id
        if ( childNodeID.includes("rootNode:")) {
            concerned_root_node = childNodeID;
        }
        childrenCount += childNodes[i].childrenCount || 1;
    }
    childrenCount--; // -1 because 2 nodes merged into 1
    clusterOptions.childrenCount = childrenCount;
    clusterOptions.font = {size: Math.sqrt(childrenCount)*0.5+30}
    clusterOptions.id = 'cluster:' + that.cluster_index;
    if (concerned_root_node !== undefined) {
        clusterOptions.icon = { size: Math.sqrt(childrenCount)*1.2 };
        clusterOptions.icon.face = 'FontAwesome'; // "Icon" can also be a custom SVG string.
        if (concerned_root_node == "rootNode:object") {
            clusterOptions.icon.code = '\uf0c8'; // "\uf007"; //"\uf1b3";//'\uf249' //'\uf05a'; //'\uf1ad'
        } else if (concerned_root_node == "rootNode:attribute") {
            clusterOptions.icon.code = '\uf2c6'; // "\uf2bb"; //"\uf03e";//"\uf0f3"
        } else if (concerned_root_node == "rootNode:tag") {
            clusterOptions.icon.code = '\uf02b'; //'\uf15a'
        } else if (concerned_root_node == "rootNode:keyType") {
            clusterOptions.icon.code = '\uf19e';//'\uf084'
        }
    }

    return clusterOptions;
}