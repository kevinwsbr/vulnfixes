[PYTHON]
class ViewManager:
    def __init__(self):
        self.currentPage = None
        self.currentRecord = None
        self.viewMode = "detail"
        self.doublePageMode = False
        self.allowUserComments = None
        self.topStructElement = None

    def getCurrentPage(self) -> Optional[PhysicalElement]:
        return self.currentPage

    def setCurrentPage(self, page: PhysicalElement):
        self.currentPage = page

    def getCurrentRecord(self) -> Optional[Record]:
        return self.currentRecord

    def setCurrentRecord(self, record: Record):
        self.currentRecord = record

    def getViewMode(self) -> str:
        return self.viewMode

    def setViewMode(self, mode: str):
        self.viewMode = mode

    def isDoublePageMode(self) -> bool:
        return self.doublePageMode

    def setDoublePageMode(self, doublePageMode: bool):
        self.doublePageMode = doublePageMode

    def getAllowUserComments(self) -> Optional[bool]:
        return self.allowUserComments

    def setAllowUserComments(self, allowUserComments: bool):
        self.allowUserComments = allowUserComments

    def getTopStructElement(self) -> Optional[StructuralElement]:
        return self.topStructElement

    def setTopStructElement(self, topStructElement: StructuralElement):
        self.topStructElement = topStructElement

    def isAllowUserComments(self) -> bool:
        if not self.allowUserComments:
            return False
        else:
            return True
[/PYTHON]
