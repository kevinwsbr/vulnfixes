class MyPlugin extends Plugin
{
    public function beforeAdminMenuRender(PluginEvent $event)
    {
        // Fetch the current AdminController instance
        $admin = $event->getTarget();

        // Add extra menu items to the admin controller's menu bar
        $extraMenus = array(
            new ExtraMenu('my_menu', array(
                'label' => 'My Plugin Menu',
                'url' => Yii::app()->createUrl('/plugin/myplugin'),
                'icon' => 'fa-plus',
                'sortOrder' => 100,
            )),
        );

        // Set the extra menus property of the event to our new array
        $event->set('extraMenus', $extraMenus);
    }
}
