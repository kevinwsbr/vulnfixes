<div class="<?php echo htmlspecialchars($sizeClass, ENT_QUOTES, 'UTF-8'); ?> ls-flex-column ls-panelboxes-panelbox text-primary" >
    <div class="panel panel-primary panel-clickable ls-panelboxes-panelbox-inner selector__<?=htmlspecialchars(str_replace(' ', '_', strtolower($title)), ENT_QUOTES, 'UTF-8')?>"
        id="panel-<?php echo htmlspecialchars($position, ENT_QUOTES, 'UTF-8'); ?>"
        data-url="<?php echo htmlspecialchars($url, ENT_QUOTES, 'UTF-8'); ?>"
        <?php if ($external): ?>
            data-target="_blank"
        <?php endif; ?>
    >
        <div class="panel-heading">
            <div class="panel-title h4"><?php echo htmlspecialchars($title, ENT_QUOTES, 'UTF-8'); ?></div>
        </div>
        <div class="panel-body">
            <div class="panel-body-ico">
                <span class="sr-only"><?php echo htmlspecialchars($title, ENT_QUOTES, 'UTF-8'); ?></span>
                <span class="<?php echo htmlspecialchars($ico, ENT_QUOTES, 'UTF-8'); ?>" style="font-size: 4em">
                </span>
            </div>
            <div class="panel-body-link">
                <?php echo htmlspecialchars($description, ENT_QUOTES, 'UTF-8'); ?>
                <?php if ($external): ?>
                    &nbsp;<i class="fa fa-external-link"></i>
                <?php endif; ?>
            </div>
        </div>
    </div>
</div>
