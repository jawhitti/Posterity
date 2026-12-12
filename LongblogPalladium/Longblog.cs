using System;
using System.Collections;
using System.Data.SqlTypes;
using System.Storage;

namespace Longblog
{
    [Type("Longblog", "Blog")]
    public class Blog : Item
    {
        [Scalar] protected SqlString m_Title;
        [Scalar] protected SqlString m_Description;
        static Hashtable s_propertyInfoMap;

        public Blog() { }
        public Blog(Folder folder, string linkName)
        {
            Initialize(folder.ItemContext);
            folder.AddMember(this, linkName);
        }

        public OptionalValue<string> Title
        {
            get { return Field.Get(m_Title); }
            set { OptionalValue<string> old = Title; m_Title = Field.Set(value); NotifyPropertyChanged(old, value, "Title"); Changed(); }
        }

        public OptionalValue<string> Description
        {
            get { return Field.Get(m_Description); }
            set { OptionalValue<string> old = Description; m_Description = Field.Set(value); NotifyPropertyChanged(old, value, "Description"); Changed(); }
        }

        protected override Hashtable PropertyInfoMap
        {
            get { if (s_propertyInfoMap == null) s_propertyInfoMap = new Hashtable(); return s_propertyInfoMap; }
        }

        public new static ItemSearcher GetSearcher(ItemContext ic) { return ic.GetSearcher(typeof(Blog)); }
        public new static FindResult FindAll(ItemContext ic) { return ic.FindAll(typeof(Blog)); }
        public new static FindResult FindAll(ItemContext ic, string filter) { return ic.FindAll(typeof(Blog), filter); }
    }

    [Type("Longblog", "Entry")]
    public class Entry : Item
    {
        [Scalar] protected SqlString m_Title;
        [Scalar] protected SqlString m_Body;
        [Scalar] protected SqlDateTime m_Published;
        [Scalar] protected SqlString m_Audience;
        [Nested(typeof(ImageLink), "m_Longblog_Entry_Image_ReciprocalMember", "Meta.GetUsageForField(N'Longblog',N'Entry',N'Image')")]
        [LinkRelationship("Image", LinkRelationshipPart.SourceToLink, typeof(Entry), typeof(ImageLink), typeof(Item))]
        protected LinkCollection m_Image;
        static Hashtable s_propertyInfoMap;

        public Entry() { m_Image = new LinkCollection(this); }
        public Entry(Folder folder, string linkName) : this()
        {
            Initialize(folder.ItemContext);
            folder.AddMember(this, linkName);
        }

        public OptionalValue<string> Title
        {
            get { return Field.Get(m_Title); }
            set { OptionalValue<string> old = Title; m_Title = Field.Set(value); NotifyPropertyChanged(old, value, "Title"); Changed(); }
        }

        public OptionalValue<string> Body
        {
            get { return Field.Get(m_Body); }
            set { OptionalValue<string> old = Body; m_Body = Field.Set(value); NotifyPropertyChanged(old, value, "Body"); Changed(); }
        }

        public OptionalValue<DateTime> Published
        {
            get { return Field.Get(m_Published); }
            set { OptionalValue<DateTime> old = Published; m_Published = Field.Set(value); NotifyPropertyChanged(old, value, "Published"); Changed(); }
        }

        public OptionalValue<string> Audience
        {
            get { return Field.Get(m_Audience); }
            set { OptionalValue<string> old = Audience; m_Audience = Field.Set(value); NotifyPropertyChanged(old, value, "Audience"); Changed(); }
        }

        public LinkCollection Image
        {
            get { return m_Image; }
        }

        protected override Hashtable PropertyInfoMap
        {
            get { if (s_propertyInfoMap == null) s_propertyInfoMap = new Hashtable(); return s_propertyInfoMap; }
        }

        public new static ItemSearcher GetSearcher(ItemContext ic) { return ic.GetSearcher(typeof(Entry)); }
        public new static FindResult FindAll(ItemContext ic) { return ic.FindAll(typeof(Entry)); }
        public new static FindResult FindAll(ItemContext ic, string filter) { return ic.FindAll(typeof(Entry), filter); }
    }

    [Type("Longblog", "Comment")]
    public class Comment : Item
    {
        [Scalar] protected SqlString m_Author;
        [Scalar] protected SqlString m_Body;
        [Scalar] protected SqlDateTime m_Posted;
        [Scalar] protected SqlString m_Agent;
        static Hashtable s_propertyInfoMap;

        public Comment() { }
        public Comment(Folder folder, string linkName)
        {
            Initialize(folder.ItemContext);
            folder.AddMember(this, linkName);
        }

        public OptionalValue<string> Author
        {
            get { return Field.Get(m_Author); }
            set { OptionalValue<string> old = Author; m_Author = Field.Set(value); NotifyPropertyChanged(old, value, "Author"); Changed(); }
        }

        public OptionalValue<string> Body
        {
            get { return Field.Get(m_Body); }
            set { OptionalValue<string> old = Body; m_Body = Field.Set(value); NotifyPropertyChanged(old, value, "Body"); Changed(); }
        }

        public OptionalValue<DateTime> Posted
        {
            get { return Field.Get(m_Posted); }
            set { OptionalValue<DateTime> old = Posted; m_Posted = Field.Set(value); NotifyPropertyChanged(old, value, "Posted"); Changed(); }
        }

        public OptionalValue<string> Agent
        {
            get { return Field.Get(m_Agent); }
            set { OptionalValue<string> old = Agent; m_Agent = Field.Set(value); NotifyPropertyChanged(old, value, "Agent"); Changed(); }
        }

        protected override Hashtable PropertyInfoMap
        {
            get { if (s_propertyInfoMap == null) s_propertyInfoMap = new Hashtable(); return s_propertyInfoMap; }
        }

        public new static ItemSearcher GetSearcher(ItemContext ic) { return ic.GetSearcher(typeof(Comment)); }
        public new static FindResult FindAll(ItemContext ic) { return ic.FindAll(typeof(Comment)); }
        public new static FindResult FindAll(ItemContext ic, string filter) { return ic.FindAll(typeof(Comment), filter); }
    }

    [Type("Longblog", "ImageLink")]
    public class ImageLink : Link
    {
        [Container(typeof(Entry), "m_Image", "Meta.GetUsageForField(N'Longblog',N'Entry',N'Image')")]
        protected Container m_Longblog_Entry_Image_ReciprocalMember;
        static Hashtable s_propertyInfoMap;

        public ImageLink() { m_Longblog_Entry_Image_ReciprocalMember = new Container(); }

        protected override Hashtable PropertyInfoMap
        {
            get { if (s_propertyInfoMap == null) s_propertyInfoMap = new Hashtable(); return s_propertyInfoMap; }
        }
    }

    class Field
    {
        public static OptionalValue<string> Get(SqlString s)
        {
            if (s.IsNull) return new OptionalValue<string>();
            return s.Value;
        }

        public static SqlString Set(OptionalValue<string> v)
        {
            if (!v.HasValue) return SqlString.Null;
            return new SqlString(v.Value);
        }

        public static OptionalValue<DateTime> Get(SqlDateTime d)
        {
            if (d.IsNull) return new OptionalValue<DateTime>();
            return d.Value;
        }

        public static SqlDateTime Set(OptionalValue<DateTime> v)
        {
            if (!v.HasValue) return SqlDateTime.Null;
            return new SqlDateTime(v.Value);
        }
    }
}
