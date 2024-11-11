<?php
    /** @var Foil\Template\Template $t */
    /** @var $t->active */
    $this->layout( 'customer.list' );
?>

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
            <thead>
            <tbody>
            <?php foreach( $t->custs as $c ):
                /** @var \IXP\Models\Customer $c */
                ?>
                <tr>
                    <td>
                        <a href="<?= route( "customer@overview" , [ 'cust' => $c->id ] ) ?>">
                            <?= $t->ee( $c->name ) ?>
                        </a>
                    </td>
                    <td>
                        <?php if( $c->autsys ): ?>
                            <a href="#">
                                <?=  $t->asNumber( $c->autsys ) ?>
                            </a>
                        <?php endif; ?>
                    </td>
                    <td>
                        <?= $t->ee( $c->peeringpolicy ) ?>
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
                        <?= \Carbon\Carbon::instance( $c->datejoin )->format( 'Y-m-d' ) ?>
                    </td>
                    <td>
                        <div class="btn-group btn-group-sm" role="group">
                            <a class="btn btn-white" href="<?= route( "customer@overview" , [ 'cust' => $c->id ] ) ?>" title="Overview">
                                <i class="fa fa-eye"></i>
                            </a>
                            <a class="btn btn-white" href="<?= route ( "customer@delete-recap", [ "cust" => $c->id ] )   ?>" title="Delete">
                                <i class="fa fa-trash"></i>
                            </a>
                        </div>
                    </td>
                </tr>
            <?php endforeach;?>
            <tbody>
        </table>
<?php $this->append() ?>
