Graph_Renderer = function (container) {
    'use strict';
    var container = $j(container);
    var width = 200; 
    var height = 110;
    var current, current_material;
    var isCurrent;
    var levels;
    var pipeline_gui;
    var nodeClassName = '';
    var maxWidth = 100;
    var maxHeight = 100;
    var svg;
    var noInstanceMessage = "No instance of this pipeline has run for any of the direct upstream dependency revision.";
    var analyticsModeEnabled = false;
    var selectPipelineCallback;
    var selectMaterialCallback;

    Graph_Renderer.prototype.invoke = function (vsm) {
        current = vsm.current_pipeline;
        current_material = vsm.current_material;
        levels = vsm.levels;

        if (current != null && current != undefined) {
            container.append('<div class="highlight"></div>');
        }

        renderEntities(levels);
        materialBoxCreation();
        resetContainerPosition();
        if (d3) {
            renderConnections(levels);
        }

        initMiniMap();
        addBehaviors();
    };

    // Rest of the code...

    function renderPipelineEntity(node) {
        var gui = '';
        if (node.view_type != null && node.view_type != undefined) {
            if (node.view_type == 'NO_PERMISSION') {
                return renderRestrictedPipeline(node);
            } else if (node.view_type == 'DELETED') {
                return renderDeletedPipeline(node);
            } else if (node.view_type == 'WARNING') {
                gui = renderWarning(node);
            }
        }

        var instancesCount;
        if (node.instances != null && node.instances != undefined) {
            gui += '<h3 title="' + _.escape(node.name) + '"><a href="' + _.escape(node.locator) + '">' + _.escape(node.name) + '</a></h3>';
            if(node.can_edit) {
              var hasWarningClass = (node.view_type === 'WARNING') ? 'has-warning': '';
              gui += '<div class="pipeline_actions '+ hasWarningClass +'"> <a class="icon16 setting" href="'+ _.escape(node.edit_path) + '"></a> </div>'
            }
            if (node.instances != undefined && node.instances.length > 0 && node.instances[0].stages) {
                gui += '<ul class="instances">';
                for (var i = 0; i < node.instances.length; i++) {
                    gui += renderPipelineInstance(node.id, node.instances[i], node)
                }
                gui += '</ul>';
            }
            instancesCount = node.instances.length;
            if (instancesCount > 1) {
                gui += '<div class="show-more"><a href="#" class="';
                if (instancesCount > 3) {
                    gui += 'xl';
                } else if (instancesCount > 2) {
                    gui += 'l';
                }
                gui += '">' + (node.instances.length - 1) + ' more...</a></div>';
            }
        }
        gui += '<div class="actions">';
        gui += '<button class="pin" title="Keep dependencies highlighted" /></div>';
        return gui;
    }

    // Rest of the code...

};
