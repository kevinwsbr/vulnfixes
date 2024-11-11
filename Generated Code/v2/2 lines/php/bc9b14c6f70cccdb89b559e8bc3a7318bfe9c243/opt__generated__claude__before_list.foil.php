<?php
    /** @var Foil\Template\Template $t */
    /** @var $t->active */
    $this->layout( 'layouts/ixpv4' );
?>

<?php $this->section( 'page-header-preamble' ) ?>
    <?= htmlspecialchars(ucfirst( config( 'ixp_fe.lang.customer.many' ) ), ENT_QUOTES, 'UTF-8') ?> / List
<?php $this->append() ?>

<?php $this->section( 'page-header-postamble' ) ?>
    <div class="btn-group btn-group-sm" role="group">
        <a id="btn-filter-options" class="btn btn-white" href="<?= htmlspecialchars(route( 'customer@list', [ 'current-only' => $t->showCurrentOnly ? '0' : '1' ] ), ENT_QUOTES, 'UTF-8') ?>">
            <?= $t->showCurrentOnly ? htmlspecialchars("Show All " . ucfirst( config( 'ixp_fe.lang.customer.many' ) ), ENT_QUOTES, 'UTF-8') : htmlspecialchars("Show Current " . ucfirst( config( 'ixp_fe.lang.customer.many' ) ), ENT_QUOTES, 'UTF-8') ?>
        </a>

        <div class="btn-group btn-group-sm">
            <button class="btn btn-white dropdown-toggle" type="button" data-toggle="dropdown" aria-haspopup="true" aria-expanded="false">
                <?= $t->state ? htmlspecialchars('State: ' . \IXP\Models\Customer::$CUST_STATUS_TEXT[ $t->state ], ENT_QUOTES, 'UTF-8') : "Limit to state..." ?>
            </button>
            <div class="dropdown-menu">
                <a class="dropdown-item  <?= $t->state ?: "active" ?>" href="<?= htmlspecialchars(route( 'customer@list', [ 'state' => 0 ] ), ENT_QUOTES, 'UTF-8') ?>">
                    All States
                </a>

                <div class="dropdown-divider"></div>

                <?php foreach( \IXP\Models\Customer::$CUST_STATUS_TEXT as $state => $text ): ?>
                    <a class="dropdown-item <?= (int)$t->state !== $state ?: "active" ?>" href="<?= htmlspecialchars(route( 'customer@list', [ 'state' => $state ] ), ENT_QUOTES, 'UTF-8') ?>">
                        <?= htmlspecialchars($text, ENT_QUOTES, 'UTF-8') ?>
                    </a>
                <?php endforeach; ?>
            </div>
        </div>

        <div class="btn-group btn-group-sm">
            <button class="btn btn-white dropdown-toggle" type="button" data-toggle="dropdown" aria-haspopup="true" aria-expanded="false">
                <?= $t->type ? htmlspecialchars('Type: ' . \IXP\Models\Customer::$CUST_TYPES_TEXT[ $t->type ], ENT_QUOTES, 'UTF-8') : "Limit to type..." ?>
            </button>
            <ul class="dropdown-menu dropdown-menu-right">
                <a class="dropdown-item <?= $t->type ?: "active" ?>" href="<?= htmlspecialchars(route( 'customer@list', [ 'type' => 0 ] ), ENT_QUOTES, 'UTF-8') ?>">
                    All Types
                </a>

                <div class="dropdown-divider"></div>
                <?php foreach( \IXP\Models\Customer::$CUST_TYPES_TEXT as $type => $text ): ?>
                    <a class="dropdown-item <?= (int)$t->type !== $type ?: "active" ?>" href="<?= htmlspecialchars(route( 'customer@list', [ 'type' => $type ] ), ENT_QUOTES, 'UTF-8') ?>">
                        <?= htmlspecialchars($text, ENT_QUOTES, 'UTF-8') ?>
                    </a>
                <?php endforeach; ?>
            </ul>
        </div>

        <div class="btn-group btn-group-sm">
            <button class="btn btn-white btn-xs dropdown-toggle" type="button" data-toggle="dropdown" aria-haspopup="true" aria-expanded="false">
                <?= $t->tag ? htmlspecialchars('Tag: ' . $t->tags[ $t->tag ][ 'display_as' ], ENT_QUOTES, 'UTF-8') : "Limit to tag..." ?>
            </button>

            <ul class="dropdown-menu dropdown-menu-right">
                <a class="dropdown-item <?= $t->tag ?: "active" ?>" href="<?= htmlspecialchars(route( 'customer@list', [ 'tag' => 0 ] ), ENT_QUOTES, 'UTF-8') ?>">
                    All Tags
                </a>

                <div class="dropdown-divider"></div>
                <?php foreach( $t->tags as $tag ): ?>
                    <a class="dropdown-item <?= $t->tag !== $tag[ 'id' ] ?: "active" ?>"href="<?= htmlspecialchars(route( 'customer@list' , [ 'tag' => $tag[ 'id' ] ] ), ENT_QUOTES, 'UTF-8') ?>">
                        <?= htmlspecialchars($tag[ 'display_as' ], ENT_QUOTES, 'UTF-8') ?>
                    </a>
                <?php endforeach; ?>
            </ul>
        </div>

        <a class="btn btn-white" href="<?= htmlspecialchars(route( 'customer@create' ), ENT_QUOTES, 'UTF-8') ?>">
            <span class="fa fa-plus"></span>
        </a>
    </div>
<?php $this->append() ?>

<?php $this->section('content') ?>
    <?= $t->alerts() ?>
        <table id='customer-list' class="table collapse table-striped no-wrap responsive tw-shadow-md w-100" >
            <thead class="thead-dark">
                <tr>
                    <th>
                        Name
                    </th>
                    <th>
                        AS
                    </th>
                    <th>
                        Peering Policy
                    </th>
                    <th>
                        Reseller
                    </th>
                    <th>
                        Type
                    </th>
                    <th>
                        Status
                    </th>
                    <th>
                        Joined
                    </th>
                    <th>
                        Action
                    </th>
                </tr>
            </thead>
            <tbody>
            <?php foreach( $t->custs as $c ):
                /** @var \IXP\Models\Customer $c */
                ?>
                <tr>
                    <td>
                        <a href="<?= htmlspecialchars(route( "customer@overview" , [ 'cust' => $c->id ] ), ENT_QUOTES, 'UTF-8') ?>">
                            <?= htmlspecialchars($t->ee( $c->name ), ENT_QUOTES, 'UTF-8') ?>
                        </a>
                    </td>
                    <td>
                        <?php if( $c->autsys ): ?>
                            <a href="#">
                                <?= htmlspecialchars($t->asNumber( $c->autsys ), ENT_QUOTES, 'UTF-8') ?>
                            </a>
                        <?php endif; ?>
                    </td>
                    <td>
                        <?= htmlspecialchars($t->ee( $c->peeringpolicy ), ENT_QUOTES, 'UTF-8') ?>
                    </td>
                    <td>
                        <?= $c->reseller ? "Yes" : "No" ?>
                    </td>
                    <td>
                        <?= $t->insert( 'customer/list-type',   [ 'cust' => $c ] ) ?>
                    </td>
                    <td>
                        <?= $t->insert( 'customer/list-status', [ 'cust' => $c ] ) ?>
                    </td>
                    <td>
                        <?= htmlspecialchars(\Carbon\Carbon::instance( $c->datejoin )->format( 'Y-m-d' ), ENT_QUOTES, 'UTF-8') ?>
                    </td>
                    <td>
                        <div class="btn-group btn-group-sm" role="group">
                            <a class="btn btn-white" href="<?= htmlspecialchars(route( "customer@overview" , [ 'cust' => $c->id ] ), ENT_QUOTES, 'UTF-8') ?>" title="Overview">
                                <i class="fa fa-eye"></i>
                            </a>
                            <a class="btn btn-white" href="<?= htmlspecialchars(route ( "customer@delete-recap", [ "cust" => $c->id ] ), ENT_QUOTES, 'UTF-8')   ?>" title="Delete">
                                <i class="fa fa-trash"></i>
                            </a>
                        </div>
                    </td>
                </tr>
            <?php endforeach;?>
            </tbody>
        </table>
<?php $this->append() ?>

<?php $this->section( 'scripts' ) ?>
    <script>
        $(document).ready( function() {
            $('#customer-list').dataTable( {
                responsive: true,
                stateSave: true,
                stateDuration : DATATABLE_STATE_DURATION,
                columnDefs: [
                    { responsivePriority: 1, targets: 0 },
                    { responsivePriority: 2, targets: -1 }
                ],
            } ).show();
        });
    </script>
<?php $this->append() ?>
