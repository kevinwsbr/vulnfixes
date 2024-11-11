 This is a class definition in PHP for a Yii framework application. The class name is `AdminController` and it's located in the namespace `application\controllers`. This controller handles various administrative tasks such as displaying menus, importing resources, and fetching extra menus from plugins.

Here are some important methods in this class:

1. `actionMenu()`: This method checks if a user group ID is provided and if it exists. It then renders the 'usergroupbar_view' partial view with the appropriate data. If no user group ID is provided, it does nothing.

2. `_filterImportedResources($extractdir, $destdir)`: This method filters imported resources from an extracted directory to a destination directory. It checks for allowed file extensions and handles copying files or reporting errors.

3. `fetchExtraMenus(array $aData)`: This method fetches extra menus from plugins that are using the 'beforeAdminMenuRender' event. It dispatches this event and returns any extra menus provided by the plugins.